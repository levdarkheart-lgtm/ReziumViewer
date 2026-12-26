/**
 * @file media_plugin_avfoundation.mm
 * @brief Opt-in SDR H.264 media host for macOS. Uses the existing viewer
 *        BGRA upload path and never owns a viewer or Metal object.
 * SPDX-License-Identifier: LGPL-2.1-only
 */
#import <AVFoundation/AVFoundation.h>
#import <Accelerate/Accelerate.h>

#include "linden_common.h"
#include "llgl.h"
#include "media_plugin_base.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <memory>

namespace
{
using Clock = std::chrono::steady_clock;
constexpr int MAX_EDGE = 4096;
constexpr auto START_TIMEOUT = std::chrono::seconds(15);

// Framework callbacks update only the operation they were created for.
// Replacing a request never leaves an outstanding block pointing at the host.
enum class Result { pending, ready, rejected };
using Completion = std::shared_ptr<std::atomic<Result>>;

bool supportedTrack(AVAssetTrack* track)
{
    if (!track || !CGAffineTransformIsIdentity(track.preferredTransform) ||
        track.formatDescriptions.count != 1) return false;

    auto format = (__bridge CMVideoFormatDescriptionRef)track.formatDescriptions.firstObject;
    if (CMFormatDescriptionGetMediaSubType(format) != kCMVideoCodecType_H264) return false;
    auto size = CMVideoFormatDescriptionGetDimensions(format);
    if (size.width <= 0 || size.height <= 0 || size.width > MAX_EDGE || size.height > MAX_EDGE) return false;
    const auto visible = CMVideoFormatDescriptionGetCleanAperture(format, true);
    const auto display = CMVideoFormatDescriptionGetPresentationDimensions(format, true, true);
    if (!CGRectEqualToRect(visible, CGRectMake(0, 0, size.width, size.height)) ||
        !CGSizeEqualToSize(display, visible.size)) return false;
    auto primaries = CMFormatDescriptionGetExtension(format, kCMFormatDescriptionExtension_ColorPrimaries);
    if (primaries && !CFEqual(primaries, kCMFormatDescriptionColorPrimaries_ITU_R_709_2)) return false;
    auto transfer = CMFormatDescriptionGetExtension(format, kCMFormatDescriptionExtension_TransferFunction);
    return !transfer || CFEqual(transfer, kCMFormatDescriptionTransferFunction_ITU_R_709_2) ||
           CFEqual(transfer, kCMFormatDescriptionTransferFunction_sRGB);
}

class VideoHost final : public MediaPluginBase
{
public:
    using MediaPluginBase::MediaPluginBase;
    ~VideoHost() override { retire(); }
    void receiveMessage(const std::string& bytes) override;

private:
    void open();
    void retire();
    void fallback();
    void tick();
    void seek(double seconds);
    void resize(const LLPluginMessage& request);
    bool writeFrame(CVPixelBufferRef frame);
    void navigation(const char* event);
    void update(bool pixels);

    AVPlayer* mPlayer = nil;
    AVPlayerItemVideoOutput* mOutput = nil;
    AVURLAsset* mAsset = nil;
    // One retained decoder image lets a paused surface resize without a new
    // presentation timestamp. It is never the viewer's shared memory.
    CVPixelBufferRef mLastFrame = nullptr;
    bool mRedraw = false;
    Completion mCheck;
    Completion mAudioCheck;
    Completion mSeek;
    std::string mURL;
    Clock::time_point mDeadline{};
    std::vector<U8> mScaled;
    U32 mEpoch = 0;
    U32 mSequence = 0;
    U32 mOutstanding = 0;
    bool mPlaying = false;
    bool mLoop = false;
    bool mHidden = false;
    bool mInvalidLayout = false;
    bool mRejected = false;
    U32 mRejectedEpoch = 0;
    bool mPresented = false;
    bool mNeedsSeek = false;
    double mPosition = 0;
    double mDuration = 0;
    float mVolume = 0;
};

void VideoHost::retire()
{
    CVPixelBufferRelease(mLastFrame);
    mLastFrame = nullptr;
    mRedraw = false;
    mPlayer.muted = YES;
    [mPlayer pause];
    [mPlayer.currentItem cancelPendingSeeks];
    [mPlayer replaceCurrentItemWithPlayerItem:nil];
    [mAsset cancelLoading];
    mPlayer = nil;
    mOutput = nil;
    mAsset = nil;
    mCheck.reset();
    mAudioCheck.reset();
    mSeek.reset();
    mPresented = false;
    mNeedsSeek = false;
    // The viewer still owns an outstanding frame until it explicitly
    // releases that token or removes the mapped segment.
}

void VideoHost::fallback()
{
    if (mRejected && mRejectedEpoch == mEpoch) return;
    retire();
    mRejected = true;
    mRejectedEpoch = mEpoch;
    LLPluginMessage message("media", "video_fallback");
    message.setValueU32("video_epoch", mEpoch);
    sendMessage(message);
}

void VideoHost::open()
{
    retire();
    mRejected = false;
    mPosition = mDuration = 0;
    if (mInvalidLayout || mURL.find('\0') != std::string::npos) return fallback();
    NSURL* url = [NSURL URLWithString:[NSString stringWithUTF8String:mURL.c_str()]];
    NSString* scheme = url.scheme.lowercaseString;
    if ((![scheme isEqualToString:@"https"] && ![scheme isEqualToString:@"http"]) ||
        !url.host.length || url.user || url.password || ![url.pathExtension.lowercaseString isEqualToString:@"mp4"])
    {
        fallback();
        return;
    }

    setStatus(STATUS_LOADING);
    mDeadline = Clock::now() + START_TIMEOUT;
    mAsset = [AVURLAsset URLAssetWithURL:url options:@{
        AVURLAssetReferenceRestrictionsKey: @(AVAssetReferenceRestrictionForbidAll)
    }];
    auto check = mCheck = std::make_shared<std::atomic<Result>>(Result::pending);
    [mAsset loadTracksWithMediaType:AVMediaTypeVideo completionHandler:^(NSArray<AVAssetTrack*>* tracks, NSError* error) {
        const bool ok = !error && tracks.count == 1 && supportedTrack(tracks.firstObject);
        check->store(ok ? Result::ready : Result::rejected);
    }];
    // A playable picture alone is insufficient. Leave other soundtracks and
    // multi-track selection to the compatibility handler.
    auto audio = mAudioCheck = std::make_shared<std::atomic<Result>>(Result::pending);
    [mAsset loadTracksWithMediaType:AVMediaTypeAudio completionHandler:^(NSArray<AVAssetTrack*>* tracks, NSError* error) {
        bool ok = !error && tracks.count <= 1;
        if (ok && tracks.count)
        {
            NSArray* formats = tracks.firstObject.formatDescriptions;
            ok = formats.count == 1 &&
                 CMFormatDescriptionGetMediaSubType((__bridge CMFormatDescriptionRef)formats.firstObject) ==
                     kAudioFormatMPEG4AAC;
        }
        audio->store(ok ? Result::ready : Result::rejected);
    }];
}

void VideoHost::seek(double seconds)
{
    if (!std::isfinite(seconds) || seconds < 0 || seconds > 1.e12) return;
    mRedraw = false;
    mPosition = seconds;
    mNeedsSeek = true;
    if (!mPlayer || mPlayer.currentItem.status != AVPlayerItemStatusReadyToPlay) return;
    [mPlayer pause];
    mPlayer.muted = YES;
    [mPlayer.currentItem cancelPendingSeeks];
    auto done = mSeek = std::make_shared<std::atomic<Result>>(Result::pending);
    mNeedsSeek = false;
    mDeadline = Clock::now() + START_TIMEOUT;
    [mPlayer seekToTime:CMTimeMakeWithSeconds(seconds, 60000)
        toleranceBefore:kCMTimeZero toleranceAfter:kCMTimeZero completionHandler:^(BOOL ok) {
            done->store(ok ? Result::ready : Result::rejected);
        }];
}

void VideoHost::navigation(const char* event)
{
    LLPluginMessage message("media_browser", event);
    message.setValue("uri", mURL);
    if (message.getName() == "navigate_complete")
    {
        message.setValueS32("result_code", 200);
        message.setValue("result_string", "OK");
    }
    sendMessage(message);
}

void VideoHost::update(bool pixels)
{
    LLPluginMessage message("media", "updated");
    message.setValueU32("video_epoch", mEpoch);
    if (pixels)
    {
        if (++mSequence == 0) ++mSequence;
        mOutstanding = mSequence;
        message.setValueU32("token", mOutstanding);
        message.setValue("segment", mTextureSegmentName);
        message.setValueS32("left", 0);
        message.setValueS32("top", 0);
        message.setValueS32("right", mWidth);
        message.setValueS32("bottom", mHeight);
    }
    message.setValueReal("current_time", mPosition);
    message.setValueReal("duration", mDuration);
    message.setValueReal("current_rate", mPlayer.rate);
    sendMessage(message);
}

bool VideoHost::writeFrame(CVPixelBufferRef frame)
{
    const size_t width = CVPixelBufferGetWidth(frame);
    const size_t height = CVPixelBufferGetHeight(frame);
    if (!width || !height || width > MAX_EDGE || height > MAX_EDGE ||
        CVPixelBufferGetPixelFormatType(frame) != kCVPixelFormatType_32BGRA ||
        CVPixelBufferIsPlanar(frame) || CVPixelBufferGetBytesPerRow(frame) < width * 4 ||
        CVPixelBufferLockBaseAddress(frame, kCVPixelBufferLock_ReadOnly) != kCVReturnSuccess) return false;

    vImage_Buffer source{CVPixelBufferGetBaseAddress(frame), height, width, CVPixelBufferGetBytesPerRow(frame)};
    vImage_Buffer target{mPixels, size_t(mHeight), size_t(mWidth), size_t(mWidth) * 4};
    bool ok = source.data != nullptr;
    if (ok && (width != target.width || height != target.height))
    {
        mScaled.resize(target.height * target.rowBytes);
        auto scaled = target;
        scaled.data = mScaled.data();
        ok = vImageScale_ARGB8888(&source, &scaled, nullptr, kvImageHighQualityResampling) == kvImageNoError;
        source = scaled;
    }
    // Same bottom-up, opaque BGRA byte layout as the VLC texture contract.
    if (ok) ok = vImageVerticalReflect_ARGB8888(&source, &target, kvImageNoFlags) == kvImageNoError;
    CVPixelBufferUnlockBaseAddress(frame, kCVPixelBufferLock_ReadOnly);
    return ok;
}

// The SLPlugin event loop serializes commands, AVPlayer observation and
// publication. Never schedule per-frame work from a decoder callback.
void VideoHost::tick()
{
    if (!mAsset) return;
    if (mCheck)
    {
        const auto video = mCheck->load();
        const auto audio = mAudioCheck->load();
        if (video == Result::rejected || audio == Result::rejected) return fallback();
        if (video == Result::pending || audio == Result::pending)
        {
            if (Clock::now() >= mDeadline) fallback();
            return;
        }
        mCheck.reset();
        mAudioCheck.reset();
        auto* item = [AVPlayerItem playerItemWithAsset:mAsset];
        mOutput = [[AVPlayerItemVideoOutput alloc] initWithPixelBufferAttributes:@{
            (id)kCVPixelBufferPixelFormatTypeKey: @(kCVPixelFormatType_32BGRA)
        }];
        [item addOutput:mOutput];
        mPlayer = [AVPlayer playerWithPlayerItem:item];
        mPlayer.muted = YES;
        mPlayer.volume = mVolume;
        mPlayer.actionAtItemEnd = AVPlayerActionAtItemEndPause;
    }
    AVPlayerItem* item = mPlayer.currentItem;
    if (item.status == AVPlayerItemStatusFailed || mPlayer.status == AVPlayerStatusFailed) return fallback();
    if (item.status != AVPlayerItemStatusReadyToPlay || (mSeek && mSeek->load() == Result::pending))
    {
        if (Clock::now() >= mDeadline) fallback();
        return;
    }
    if (mNeedsSeek) return seek(mPosition);
    if (mSeek)
    {
        if (mSeek->load() != Result::ready) return fallback();
        mSeek.reset();
        mPlayer.muted = !mPresented;
        if (mPlaying) [mPlayer play];
        if (mPresented) setStatus(mPlaying ? STATUS_PLAYING : STATUS_PAUSED);
    }

    if (mPlaying && mStatus == STATUS_LOADING && mPlayer.rate == 0) [mPlayer play];
    const CMTime now = mPlayer.currentTime;
    if (CMTIME_IS_NUMERIC(now)) mPosition = CMTimeGetSeconds(now);
    if (CMTIME_IS_NUMERIC(item.duration)) mDuration = CMTimeGetSeconds(item.duration);

    if (mPresented && mPlaying && mDuration > 0 && mPosition >= mDuration && mPlayer.rate == 0)
    {
        if (mLoop) return seek(0);
        mPlaying = false;
        setStatus(STATUS_DONE);
        return update(false);
    }

    if (!mPixels || (mHidden && mPresented) || mOutstanding)
    {
        mDeadline = Clock::now() + START_TIMEOUT;
        return;
    }
    const bool available = [mOutput hasNewPixelBufferForItemTime:now];
    if (mRedraw && mLastFrame && !available)
    {
        mRedraw = false;
        if (!writeFrame(mLastFrame)) return fallback();
        return update(true);
    }
    if (!available)
    {
        if (!mPresented && Clock::now() >= mDeadline) fallback();
        return;
    }
    CVPixelBufferRef frame = [mOutput copyPixelBufferForItemTime:now itemTimeForDisplay:nil];
    if (!frame)
    {
        if (!mPresented && Clock::now() >= mDeadline) fallback();
        return;
    }
    CVPixelBufferRelease(mLastFrame);
    mLastFrame = frame;
    // Allow a hidden source to start its authorized audio, without publishing
    // pixels until visible. A paused or ended item may need this first image.
    mRedraw = mHidden;
    if (!mHidden && !writeFrame(frame)) return fallback();

    if (!mPresented)
    {
        mPresented = true;
        navigation("navigate_begin");
        navigation("location_changed");
        navigation("navigate_complete");
        mPlayer.muted = NO;
        setStatus(mPlaying ? STATUS_PLAYING : STATUS_PAUSED);
    }
    update(!mHidden);
}

void VideoHost::resize(const LLPluginMessage& request)
{
    const std::string name = request.getValue("name");
    const auto segment = mSharedSegments.find(name);
    const int width = request.getValueS32("width");
    const int height = request.getValueS32("height");
    const int tw = request.getValueS32("texture_width");
    const int th = request.getValueS32("texture_height");
    mPixels = nullptr;
    if (segment == mSharedSegments.end() || width <= 0 || height <= 0 ||
        width > MAX_EDGE || height > MAX_EDGE || tw != width || th != height ||
        segment->second.mSize < size_t(width) * height * 4)
    {
        mInvalidLayout = true;
        if (mEpoch) fallback();
        return;
    }
    mInvalidLayout = false;
    mTextureSegmentName = name;
    mPixels = static_cast<unsigned char*>(segment->second.mAddress);
    mWidth = width;
    mHeight = height;
    LLPluginMessage response("media", "size_change_response");
    response.setValue("name", name);
    response.setValueS32("width", width);
    response.setValueS32("height", height);
    response.setValueS32("texture_width", tw);
    response.setValueS32("texture_height", th);
    sendMessage(response);
    // A paused item may not deliver a second buffer at the same time.
    mRedraw = mPresented && !mSeek && !mNeedsSeek;
}

void VideoHost::receiveMessage(const std::string& bytes)
{
    LLPluginMessage request;
    if (request.parse(bytes) < 0) return;
    const auto group = request.getClass();
    const auto command = request.getName();
    if (group == "base")
    {
        if (command == "init")
        {
            LLPluginMessage response("base", "init_response");
            LLSD versions = LLSD::emptyMap();
            versions["base"] = LLPLUGIN_MESSAGE_CLASS_BASE_VERSION;
            versions["media"] = LLPLUGIN_MESSAGE_CLASS_MEDIA_VERSION;
            versions["media_time"] = LLPLUGIN_MESSAGE_CLASS_MEDIA_TIME_VERSION;
            response.setValueLLSD("versions", versions);
            response.setValue("plugin_version", "AVFoundation H.264 preview");
            sendMessage(response);
        }
        else if (command == "idle") tick();
        else if (command == "cleanup")
        {
            retire();
            sendMessage(LLPluginMessage("base", "goodbye"));
        }
        else if (command == "force_exit") mDeleteMe = true;
        else if (command == "shm_added")
        {
            const auto size = request.getValueS32("size");
            void* ptr = request.getValuePointer("address");
            if (ptr && size > 0) mSharedSegments.emplace(request.getValue("name"), SharedSegmentInfo{ptr, size_t(size)});
        }
        else if (command == "shm_remove")
        {
            const auto name = request.getValue("name");
            if (mTextureSegmentName == name)
            {
                mPixels = nullptr;
                mTextureSegmentName.clear();
                mOutstanding = 0;
            }
            mSharedSegments.erase(name);
            LLPluginMessage response("base", "shm_remove_response");
            response.setValue("name", name);
            sendMessage(response);
        }
    }
    else if (group == "media")
    {
        if (command == "init")
        {
            LLPluginMessage params("media", "texture_params");
            params.setValueS32("default_width", 1024);
            params.setValueS32("default_height", 1024);
            params.setValueS32("depth", 4);
            // Legacy protocol constants describe bytes, never graphics calls.
            params.setValueU32("internalformat", GL_RGB8);
            params.setValueU32("format", GL_BGRA);
            params.setValueU32("type", GL_UNSIGNED_BYTE);
            params.setValueBoolean("coords_opengl", true);
            sendMessage(params);
        }
        else if (command == "size_change") resize(request);
        else if (command == "frame_consumed")
        {
            if (mOutstanding == request.getValueU32("token")) mOutstanding = 0;
        }
        else if (command == "load_uri")
        {
            mEpoch = request.getValueU32("video_epoch");
            mURL = request.getValue("uri");
            mPlaying = true;
            open();
        }
        else if (command == "set_priority")
        {
            auto priority = request.getValue("priority");
            mHidden = priority == "hidden" || priority == "unloaded" || priority == "stopped";
        }
    }
    else if (group == "media_time")
    {
        if (command == "start")
        {
            mPlaying = true;
            if (mRejected) return fallback();
            if (!mAsset && !mURL.empty()) return open();
            if (mStatus == STATUS_DONE) seek(0);
            if (mPresented && !mSeek)
            {
                [mPlayer play];
                setStatus(STATUS_PLAYING);
            }
        }
        else if (command == "stop")
        {
            mEpoch = request.getValueU32("video_epoch");
            mPlaying = false;
            mRejected = false;
            retire();
            mPosition = 0;
            setStatus(STATUS_DONE);
            update(false);
        }
        else if (command == "pause")
        {
            mPlaying = false;
            [mPlayer pause];
            if (mPresented) setStatus(STATUS_PAUSED);
        }
        else if (command == "seek")
        {
            mEpoch = request.getValueU32("video_epoch");
            if (mRejected) return fallback();
            seek(request.getValueReal("time"));
        }
        else if (command == "set_loop") mLoop = request.getValueBoolean("loop");
        else if (command == "set_volume")
        {
            double volume = request.getValueReal("volume");
            if (std::isfinite(volume)) mPlayer.volume = mVolume = std::clamp(volume, 0., 1.);
        }
    }
}
} // namespace

int init_media_plugin(LLPluginInstance::sendMessageFunction send, void* host,
                      LLPluginInstance::sendMessageFunction* receive, void** instance)
{
    *instance = new VideoHost(send, host);
    *receive = MediaPluginBase::staticReceiveMessage;
    return 0;
}
