/**
 * @file media_plugin_avfoundation.mm
 * @brief Direct audio and video playback on macOS. Uses the existing viewer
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

class VideoHost final : public MediaPluginBase
{
public:
    using MediaPluginBase::MediaPluginBase;
    ~VideoHost() override { retire(); }
    void receiveMessage(const std::string& bytes) override;

private:
    void open();
    void retire();
    void fail(bool unsupported);
    void ready();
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
    Completion mSeek;
    std::string mURL;
    Clock::time_point mDeadline{};
    Clock::time_point mNextAudioUpdate{};
    bool mTracksChecked = false;
    bool mAudioOnly = false;
    std::vector<U8> mScaled;
    U32 mEpoch = 0;
    U32 mSequence = 0;
    U32 mOutstanding = 0;
    bool mPlaying = false;
    bool mLoop = false;
    bool mHidden = false;
    bool mInvalidLayout = false;
    bool mRejected = false;
    bool mUnsupported = false;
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
    mTracksChecked = mAudioOnly = false;
    mNextAudioUpdate = {};
    mSeek.reset();
    mPresented = false;
    mNeedsSeek = false;
    // The viewer still owns an outstanding frame until it explicitly
    // releases that token or removes the mapped segment.
}

void VideoHost::fail(bool unsupported)
{
    if (mRejected && mRejectedEpoch == mEpoch) return;
    retire();
    mRejected = true;
    mUnsupported = unsupported;
    mPlaying = false;
    setStatus(STATUS_ERROR);
    mRejectedEpoch = mEpoch;
    LLPluginMessage message("media", "playback_failed");
    message.setValueBoolean("unsupported", unsupported);
    message.setValueU32("video_epoch", mEpoch);
    sendMessage(message);
}

void VideoHost::open()
{
    retire();
    mRejected = false;
    mPosition = mDuration = 0;
    if (mInvalidLayout || mURL.find('\0') != std::string::npos) return fail(true);
    NSURL* url = [NSURL URLWithString:[NSString stringWithUTF8String:mURL.c_str()]];
    NSString* scheme = url.scheme.lowercaseString;
    if ((![scheme isEqualToString:@"https"] && ![scheme isEqualToString:@"http"]) ||
        !url.host.length || url.user || url.password)
    {
        return fail(true);
    }

    // Do not infer the codec from the suffix. In particular a radio station
    // may use the root URL, and a playlist may not have static asset tracks.
    setStatus(STATUS_LOADING);
    mDeadline = Clock::now() + START_TIMEOUT;
    mAsset = [AVURLAsset URLAssetWithURL:url options:@{
        AVURLAssetReferenceRestrictionsKey: @(AVAssetReferenceRestrictionForbidAll)
    }];
    if (!mAsset) return fail(true);
    auto* item = [AVPlayerItem playerItemWithAsset:mAsset];
    mOutput = [[AVPlayerItemVideoOutput alloc] initWithPixelBufferAttributes:@{
        (id)kCVPixelBufferPixelFormatTypeKey: @(kCVPixelFormatType_32BGRA)
    }];
    [item addOutput:mOutput];
    mPlayer = [AVPlayer playerWithPlayerItem:item];
    mPlayer.muted = YES;
    mPlayer.volume = mVolume;
    mPlayer.actionAtItemEnd = AVPlayerActionAtItemEndPause;
    if (!mPlayer) fail(false);
}

void VideoHost::ready()
{
    mPresented = true;
    navigation("navigate_begin");
    navigation("location_changed");
    navigation("navigate_complete");
    mPlayer.muted = NO;
    setStatus(mPlaying ? STATUS_PLAYING : STATUS_PAUSED);
}

void VideoHost::seek(double seconds)
{
    if (!std::isfinite(seconds) || seconds < 0 || seconds > 1.e12) return;
    mRedraw = false;
    mPosition = seconds;
    mNextAudioUpdate = {};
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
    // The viewer consumes bottom-up, opaque BGRA pixels.
    if (ok) ok = vImageVerticalReflect_ARGB8888(&source, &target, kvImageNoFlags) == kvImageNoError;
    CVPixelBufferUnlockBaseAddress(frame, kCVPixelBufferLock_ReadOnly);
    return ok;
}

// The SLPlugin event loop serializes commands, AVPlayer observation and
// publication. Never schedule per-frame work from a decoder callback.
void VideoHost::tick()
{
    if (!mAsset) return;
    AVPlayerItem* item = mPlayer.currentItem;
    if (item.status == AVPlayerItemStatusFailed || mPlayer.status == AVPlayerStatusFailed)
    {
        NSError* error = item.error ?: mPlayer.error;
        const bool unsupported = [error.domain isEqualToString:AVFoundationErrorDomain] &&
            (error.code == AVErrorFileFormatNotRecognized || error.code == AVErrorFileFailedToParse ||
             error.code == AVErrorDecoderNotFound || error.code == AVErrorDecodeFailed ||
             error.code == AVErrorOperationNotSupportedForAsset);
        return fail(unsupported);
    }
    if (item.status != AVPlayerItemStatusReadyToPlay || (mSeek && mSeek->load() == Result::pending))
    {
        if (Clock::now() >= mDeadline) fail(false);
        return;
    }
    if (!mTracksChecked)
    {
        // AVPlayer resolves remote and HLS tracks asynchronously. Never label
        // a silent, unresolved item as an audio stream.
        bool audio = false, video = false, decodable = false;
        for (AVPlayerItemTrack* track in item.tracks)
        {
            AVMediaType type = track.assetTrack.mediaType;
            if ([type isEqualToString:AVMediaTypeVideo])
            {
                video = true;
                decodable |= track.assetTrack.decodable;
            }
            if (track.enabled && [type isEqualToString:AVMediaTypeAudio]) audio = true;
        }
        // Some containers open with no usable video decoder. Do not silently
        // play just their soundtrack or wait for a frame that cannot arrive.
        if (video && !decodable) return fail(true);
        mTracksChecked = audio || video;
        mAudioOnly = audio && !video && CGSizeEqualToSize(item.presentationSize, CGSizeZero);
    }
    if (mNeedsSeek) return seek(mPosition);
    if (mSeek)
    {
        if (mSeek->load() != Result::ready) return fail(false);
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

    if (mAudioOnly)
    {
        if (!mPresented) ready();
        if (Clock::now() >= mNextAudioUpdate)
        {
            update(false);
            mNextAudioUpdate = Clock::now() + std::chrono::milliseconds(250);
        }
        return;
    }
    if (!mPixels || (mHidden && mPresented) || mOutstanding) return;
    const bool available = [mOutput hasNewPixelBufferForItemTime:now];
    if (mRedraw && mLastFrame && !available)
    {
        mRedraw = false;
        if (!writeFrame(mLastFrame)) return fail(true);
        return update(true);
    }
    if (!available)
    {
        if (!mPresented && Clock::now() >= mDeadline) fail(true);
        return;
    }
    CVPixelBufferRef frame = [mOutput copyPixelBufferForItemTime:now itemTimeForDisplay:nil];
    if (!frame)
    {
        if (!mPresented && Clock::now() >= mDeadline) fail(true);
        return;
    }
    CVPixelBufferRelease(mLastFrame);
    mLastFrame = frame;
    // Allow a hidden source to start its authorized audio, without publishing
    // pixels until visible. A paused or ended item may need this first image.
    mRedraw = mHidden;
    if (!mHidden && !writeFrame(frame)) return fail(true);

    if (!mPresented) ready();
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
        if (mEpoch) fail(true);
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
            response.setValue("plugin_version", "AVFoundation");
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
            if (mRejected) return fail(mUnsupported);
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
            if (mRejected) return fail(mUnsupported);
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
