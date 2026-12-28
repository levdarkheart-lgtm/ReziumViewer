// Rezium Viewer, 2026. Licensed under the GNU LGPL version 2.1 only.
// Login artwork uses local macOS symbols and public destination JPEGs and PNGs only.
#include "alloginart.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <mutex>
#import <Accelerate/Accelerate.h>
#import <VideoToolbox/VideoToolbox.h>
#import <simd/simd.h>

#import <AppKit/AppKit.h>
#import <ImageIO/ImageIO.h>

namespace ALLogin
{
namespace
{
    // Convert Quartz's top row first, premultiplied RGBA to the viewer's
    // bottom row first, straight-alpha UI textures.
    template<typename Draw>
    Pixels bitmap(int width, int height, Draw draw)
    {
        Pixels          out{ width, height, std::vector<uint8_t>(width * height * 4) };
        CGColorSpaceRef space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        CGContextRef    ctx   = CGBitmapContextCreate(out.bytes.data(), width, height, 8, 4 * width, space, kCGImageAlphaPremultipliedLast);
        CGColorSpaceRelease(space);
        if (!ctx)
            return {};
        CGContextTranslateCTM(ctx, 0, height);
        CGContextScaleCTM(ctx, 1, -1);
        draw(ctx);
        CGContextRelease(ctx);
        for (size_t i = 0; i < out.bytes.size(); i += 4)
        {
            int alpha = out.bytes[i + 3];
            if (alpha && alpha != 255)
                for (int j = 0; j < 3; ++j)
                    out.bytes[i + j] = std::min(255, out.bytes[i + j] * 255 / alpha);
        }
        return out;
    }

    void clip(CGContextRef context, CGRect rect, CGFloat radius)
    {
        CGPathRef path = CGPathCreateWithRoundedRect(rect, radius, radius, nullptr);
        CGContextAddPath(context, path);
        CGContextClip(context);
        CGPathRelease(path);
    }

    // The bitmap is drawn in Quartz coordinates and flipped once for LLUI.
    void gradient(CGContextRef context, CGFloat bottom, CGFloat top, const CGFloat (&colors)[8])
    {
        CGColorSpaceRef space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        CGGradientRef   fill  = CGGradientCreateWithColorComponents(space, colors, nullptr, 2);
        CGContextDrawLinearGradient(context, fill, CGPointMake(0, bottom), CGPointMake(0, top), 0);
        CGGradientRelease(fill);
        CGColorSpaceRelease(space);
    }
} // namespace

Pixels rounded(int radius)
{
    int size = 2 * radius + 4;
    return bitmap(size, size,
                  [=](CGContextRef context)
                  {
                      CGRect rect = CGRectMake(0, 0, size, size);
                      clip(context, rect, radius);
                      CGContextSetGrayFillColor(context, 1, 1);
                      CGContextFillRect(context, rect);
                  });
}

Pixels primaryButton()
{
    return bitmap(48, 48,
                  [](CGContextRef context)
                  {
                      clip(context, CGRectMake(0, 0, 48, 48), 10);
                      gradient(context, 0, 48, { 0.0, 0.30, 0.89, 1, 0.01, 0.53, 1.0, 1 });
                  });
}

Pixels checkbox(bool checked)
{
    return bitmap(16, 16,
                  [checked](CGContextRef context)
                  {
                      clip(context, CGRectMake(0, 0, 16, 16), 4);
                      if (!checked)
                      {
                          CGContextSetGrayFillColor(context, 1, .55);
                          CGContextFillRect(context, CGRectMake(0, 0, 16, 16));
                          clip(context, CGRectMake(1, 1, 14, 14), 3);
                          CGContextSetRGBFillColor(context, .11, .13, .18, 1);
                          CGContextFillRect(context, CGRectMake(0, 0, 16, 16));
                          return;
                      }
                      CGContextSetRGBFillColor(context, 0, .48, 1, 1);
                      CGContextFillRect(context, CGRectMake(0, 0, 16, 16));
                      CGContextSetGrayStrokeColor(context, 1, 1);
                      CGContextSetLineWidth(context, 1.9);
                      CGContextMoveToPoint(context, 3.8, 8);
                      CGContextAddLineToPoint(context, 7, 4.9);
                      CGContextAddLineToPoint(context, 12.4, 11.6);
                      CGContextStrokePath(context);
                      CGContextSetGrayFillColor(context, 1, 1);
                      CGContextFillEllipseInRect(context, CGRectMake(2.85, 7.05, 1.9, 1.9));
                      CGContextFillEllipseInRect(context, CGRectMake(11.45, 10.65, 1.9, 1.9));
                  });
}

Pixels symbol(const char* name)
{
    NSImage* image = [NSImage imageWithSystemSymbolName:[NSString stringWithUTF8String:name] accessibilityDescription:nil];
    if (!image)
        return {};
    auto result = bitmap(48, 48,
                         [&](CGContextRef ctx)
                         {
                             [NSGraphicsContext saveGraphicsState];
                             NSGraphicsContext.currentContext = [NSGraphicsContext graphicsContextWithCGContext:ctx flipped:NO];
                             CGFloat scale                    = 48 / std::max(image.size.width, image.size.height);
                             CGFloat w = image.size.width * scale, h = image.size.height * scale;
                             [image drawInRect:NSMakeRect((48 - w) / 2, (48 - h) / 2, w, h)];
                             [NSGraphicsContext restoreGraphicsState];
                         });
    for (size_t i = 0; i < result.bytes.size(); i += 4)
        result.bytes[i] = result.bytes[i + 1] = result.bytes[i + 2] = 255;
    return result;
}

bool reduceMotion()
{ return NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion; }

namespace
{
    // Allow a 4x pass on the 657 x 394 guide original. Keep both textures and
    // cache allocations bounded when a feed supplies other dimensions.
    constexpr size_t maxPixels = 4200000;

    // VideoToolbox image mode accepts IOSurface-backed 16-bit float RGBA. Flip
    // from bottom-up LLUI order on input and back on output. All calls are on a
    // worker thread and never trigger a model download.
    VTFrameProcessorFrame* frame(int width, int height)
    {
        CVPixelBufferRef buffer     = nullptr;
        NSDictionary*    attributes = @{(__bridge NSString*)kCVPixelBufferIOSurfacePropertiesKey: @{}};
        if (CVPixelBufferCreate(kCFAllocatorDefault, width, height, kCVPixelFormatType_64RGBAHalf, (__bridge CFDictionaryRef)attributes,
                                &buffer) != kCVReturnSuccess)
            return nil;
        CVBufferSetAttachment(buffer, kCVImageBufferColorPrimariesKey, kCVImageBufferColorPrimaries_ITU_R_709_2,
                              kCVAttachmentMode_ShouldPropagate);
        CVBufferSetAttachment(buffer, kCVImageBufferTransferFunctionKey, kCVImageBufferTransferFunction_sRGB,
                              kCVAttachmentMode_ShouldPropagate);
        auto* result = [[VTFrameProcessorFrame alloc] initWithBuffer:buffer presentationTimeStamp:kCMTimeZero];
        CVPixelBufferRelease(buffer);
        return result;
    }

    Pixels resolve(const Pixels& source)
    {
        const int w = source.width, h = source.height;
        if (![VTSuperResolutionScalerConfiguration isSupported] || w < 32 || h < 32 || w > 960 || h > 960 ||
            size_t(w * h) * 16 > maxPixels || ![VTSuperResolutionScalerConfiguration.supportedScaleFactors containsObject:@4])
            return {};
        auto* config =
            [[VTSuperResolutionScalerConfiguration alloc] initWithFrameWidth:w
                                                                 frameHeight:h
                                                                 scaleFactor:4
                                                                   inputType:VTSuperResolutionScalerConfigurationInputTypeImage
                                                          usePrecomputedFlow:NO
                                                       qualityPrioritization:VTSuperResolutionScalerConfigurationQualityPrioritizationNormal
                                                                    revision:VTSuperResolutionScalerConfigurationRevision1];
        if (!config || config.configurationModelStatus != VTSuperResolutionScalerConfigurationModelStatusReady ||
            ![config.frameSupportedPixelFormats containsObject:@(kCVPixelFormatType_64RGBAHalf)])
            return {};
        auto* input  = frame(w, h);
        auto* output = frame(4 * w, 4 * h);
        if (!input || !output || CVPixelBufferLockBaseAddress(input.buffer, 0) != kCVReturnSuccess)
            return {};
        auto*  base   = static_cast<uint8_t*>(CVPixelBufferGetBaseAddress(input.buffer));
        size_t stride = CVPixelBufferGetBytesPerRow(input.buffer);
        for (int j = 0; j < h; ++j)
        {
            auto*       line = reinterpret_cast<simd_half4*>(base + j * stride);
            const auto* src  = source.bytes.data() + 4 * (h - 1 - j) * w;
            for (int i = 0; i < w; ++i)
            {
                simd_uchar4 p;
                memcpy(&p, src + 4 * i, 4);
                line[i] = __builtin_convertvector(p, simd_half4) * (__fp16)(1.f / 255.f);
            }
        }
        CVPixelBufferUnlockBaseAddress(input.buffer, 0);
        auto* params = [[VTSuperResolutionScalerParameters alloc] initWithSourceFrame:input
                                                                        previousFrame:nil
                                                                  previousOutputFrame:nil
                                                                          opticalFlow:nil
                                                                       submissionMode:VTSuperResolutionScalerParametersSubmissionModeRandom
                                                                     destinationFrame:output];
        if (!params)
            return {};
        auto* processor = [[VTFrameProcessor alloc] init];
        if (![processor startSessionWithConfiguration:config error:nil])
            return {};
        bool success = [processor processWithParameters:params error:nil];
        [processor endSession];
        if (!success || CVPixelBufferLockBaseAddress(output.buffer, kCVPixelBufferLock_ReadOnly) != kCVReturnSuccess)
            return {};
        Pixels result{ 4 * w, 4 * h, std::vector<uint8_t>(64 * w * h) };
        base   = static_cast<uint8_t*>(CVPixelBufferGetBaseAddress(output.buffer));
        stride = CVPixelBufferGetBytesPerRow(output.buffer);
        for (int j = 0; j < 4 * h; ++j)
        {
            const auto* line = reinterpret_cast<const simd_half4*>(base + j * stride);
            auto*       dst  = result.bytes.data() + 16 * (4 * h - 1 - j) * w;
            for (int i = 0; i < 4 * w; ++i)
            {
                auto values = simd_clamp(line[i], (simd_half4)0, (simd_half4)1);
                auto pixel  = __builtin_convertvector(values * (__fp16)255.f + (__fp16).5f, simd_uchar4);
                pixel[3]    = 255;
                memcpy(dst + 4 * i, &pixel, 4);
            }
        }
        CVPixelBufferUnlockBaseAddress(output.buffer, kCVPixelBufferLock_ReadOnly);
        return result;
    }

} // namespace
Photo photo(std::span<const uint8_t> bytes)
{
    @autoreleasepool
    {
        constexpr uint8_t png[]  = { 0x89, 'P', 'N', 'G', 13, 10, 26, 10 };
        constexpr uint8_t jpeg[] = { 0xff, 0xd8, 0xff };
        if (bytes.size() < sizeof(png) || bytes.size() > 4 * 1024 * 1024 ||
            (memcmp(bytes.data(), png, sizeof(png)) && memcmp(bytes.data(), jpeg, sizeof(jpeg))))
            return {};
        NSData*          data = [NSData dataWithBytesNoCopy:const_cast<uint8_t*>(bytes.data()) length:bytes.size() freeWhenDone:NO];
        CGImageSourceRef src  = CGImageSourceCreateWithData((__bridge CFDataRef)data, nullptr);
        if (!src)
            return {};
        // Bound memory even for compressed inputs with oversized headers.
        NSDictionary* metadata = CFBridgingRelease(CGImageSourceCopyPropertiesAtIndex(src, 0, nullptr));
        NSUInteger    width    = [metadata[(__bridge NSString*)kCGImagePropertyPixelWidth] unsignedIntegerValue];
        NSUInteger    height   = [metadata[(__bridge NSString*)kCGImagePropertyPixelHeight] unsignedIntegerValue];
        if (!width || !height || width > 4096 || height > 4096)
        {
            CFRelease(src);
            return {};
        }
        NSDictionary* options = @{
            (__bridge NSString*)kCGImageSourceCreateThumbnailFromImageAlways: @YES,
            (__bridge NSString*)kCGImageSourceCreateThumbnailWithTransform: @YES,
            (__bridge NSString*)kCGImageSourceThumbnailMaxPixelSize: @1280,
        };
        CGImageRef image = CGImageSourceCreateThumbnailAtIndex(src, 0, (__bridge CFDictionaryRef)options);
        CFRelease(src);
        if (!image)
            return {};
        int   w = (int)CGImageGetWidth(image), h = (int)CGImageGetHeight(image);
        Photo result;
        if (w > 0 && h > 0 && w <= 1280 && h <= 1280)
        {
            result.full = bitmap(w, h, [&](CGContextRef context) { CGContextDrawImage(context, CGRectMake(0, 0, w, h), image); });
            result.card = bitmap(384, 224,
                                 [&](CGContextRef context)
                                 {
                                     clip(context, CGRectMake(0, 0, 384, 224), 17);
                                     CGFloat scale = std::max(384. / w, 224. / h);
                                     CGContextSetInterpolationQuality(context, kCGInterpolationHigh);
                                     CGContextDrawImage(
                                         context, CGRectMake((384 - w * scale) / 2, (224 - h * scale) / 2, w * scale, h * scale), image);
                                     gradient(context, 0, 162, { 0.01, 0.025, 0.07, .98, 0.01, 0.025, 0.07, 0 });
                                 });
        }
        CGImageRelease(image);
        return result;
    }
}

namespace
{
    // Keep the subject in focus and soften peripheral detail behind the controls.
    // Work on the finished still only, never per frame or on a thumbnail.
    void finish(Pixels& image)
    {
        const int w = image.width, h = image.height;
        if (w < 40 || h < 40)
            return;
        std::vector<uint8_t> blurred(image.bytes.size());
        vImage_Buffer        input{ image.bytes.data(), size_t(h), size_t(w), size_t(4 * w) };
        vImage_Buffer        low{ blurred.data(), size_t(h), size_t(w), size_t(4 * w) };
        if (vImageTentConvolve_ARGB8888(&input, &low, nullptr, 0, 0, 37, 37, nullptr, kvImageEdgeExtend) != kvImageNoError)
            return;

        for (int j = 0; j < h; ++j)
        {
            const float y = (float(j) / h - .56f) * 2.4f;
            for (int i = 0; i < w; ++i)
            {
                int         offset = 4 * (j * w + i);
                auto*       p      = image.bytes.data() + offset;
                auto*       q      = blurred.data() + offset;
                float       x      = (float(i) / w - .45f) * 1.65f;
                float       r      = std::clamp(x * x + y * y - .22f, 0.f, 1.f);
                float       mix    = r * r * (3.f - 2.f * r) * .94f;
                const float lum    = (p[0] * .2126f + p[1] * .7152f + p[2] * .0722f);
                const float soft   = (q[0] * .2126f + q[1] * .7152f + q[2] * .0722f);
                const float mid    = (lum + mix * (soft - lum)) / 255.f;
                const float shadow = (1.f - mid) * (1.f - mid);
                const float light  = mid * mid;
                for (int c = 0; c < 3; ++c)
                {
                    const float value = p[c] + mix * (q[c] - p[c]);
                    const float tint  = (c == 2 ? 18.f : c == 1 ? 5.f : -4.f) * shadow + (c == 0 ? 11.f : c == 1 ? 3.f : -6.f) * light;
                    float       out   = value + .10f * (value - mid * 255.f) + 32.f * (mid - .34f) * mid * (1.f - mid) + tint;
                    p[c]              = uint8_t(std::clamp(out, 0.f, 255.f));
                }
            }
        }
    }
} // namespace

void prepareBackdrop(Photo& image)
{
    auto& source = image.full;
    if (image.quality != Quality::Source || source.bytes.empty() || source.width <= 0 || source.height <= 0 || source.width > 1280 ||
        source.height > 1280 || source.bytes.size() != 4 * source.width * source.height)
        return;
    @autoreleasepool
    {
        auto result = resolve(source);
        if (!result.bytes.empty())
        {
            image.quality = Quality::SuperResolution;
        }
        else
        {
            // Unsupported model, size or unavailable system resources. Keep
            // the authentic image available without downloading anything.
            const int    w = source.width, h = source.height;
            const double scale = std::min({ 3., 2048. / std::max(w, h), std::sqrt(double(maxPixels) / (w * h)) });
            const int    width = int(scale * w), height = int(scale * h);
            result = Pixels{ width, height, std::vector<uint8_t>(4 * width * height) };
            vImage_Buffer input{ source.bytes.data(), size_t(h), size_t(w), size_t(4 * w) };
            vImage_Buffer output{ result.bytes.data(), size_t(height), size_t(width), size_t(4 * width) };
            if (vImageScale_ARGB8888(&input, &output, nullptr, kvImageHighQualityResampling) != kvImageNoError)
                return;
            image.quality = Quality::Resampled;
        }
        finish(result);
        source = std::move(result);
    }
}

namespace
{
    // Two pages of four photos, capped at 131 MiB in the viewer cache. No
    // credentials, location or counts. Change the version for a different grade,
    // crop or pixel format. Only these eight files can be replaced.
    namespace fs                 = std::filesystem;
    constexpr int      slots     = 8;
    constexpr uint32_t version   = 0x524c4702;
    constexpr int      cardBytes = 384 * 224 * 4;
    struct Header
    {
        uint32_t magic, width, height, length, quality;
        char     key[256];
    };
    std::mutex writeMutex;

    fs::path slotPath(const std::string& directory, int index)
    { return fs::path(directory) / ("rezium-login-" + std::to_string(index) + ".bin"); }

    bool matches(const Header& header, const std::string& url)
    {
        return header.magic == version && header.length == url.size() && header.length <= sizeof(header.key) &&
               std::memcmp(header.key, url.data(), header.length) == 0;
    }
} // namespace

Photo cachedPhoto(const std::string& directory, const std::string& url)
{
    if (directory.empty() || url.empty())
        return {};
    for (int i = 0; i < slots; ++i)
    {
        auto            path = slotPath(directory, i);
        std::error_code error;
        if (!fs::is_regular_file(fs::symlink_status(path, error)))
            continue;
        auto stamp = fs::last_write_time(path, error);
        auto now   = fs::file_time_type::clock::now();
        if (error || stamp > now || now - stamp >= std::chrono::hours(24))
            continue;
        std::ifstream input(path, std::ios::binary);
        Header        header{};
        if (!input.read(reinterpret_cast<char*>(&header), sizeof(header)) || !matches(header, url))
            continue;
        if (!header.width || !header.height || header.width > 3840 || header.height > 3840 ||
            header.quality > uint32_t(Quality::SuperResolution) || header.width * header.height > maxPixels)
            continue;
        const size_t size = 4 * header.width * header.height;
        if (fs::file_size(path, error) != sizeof(header) + size + cardBytes || error)
            continue;
        Photo result{ { int(header.width), int(header.height), std::vector<uint8_t>(size) },
                      { 384, 224, std::vector<uint8_t>(cardBytes) },
                      Quality(header.quality) };
        if (input.read(reinterpret_cast<char*>(result.full.bytes.data()), size) &&
            input.read(reinterpret_cast<char*>(result.card.bytes.data()), cardBytes))
            return result;
    }
    return {};
}

bool cachePhoto(const std::string& directory, const std::string& url, const Photo& image)
{
    const auto& full = image.full;
    if (directory.empty() || url.empty() || url.size() > sizeof(Header::key) || full.width <= 0 || full.height <= 0 || full.width > 3840 ||
        full.height > 3840 || size_t(full.width * full.height) > maxPixels || full.bytes.size() != 4 * full.width * full.height ||
        image.card.width != 384 || image.card.height != 224 || image.card.bytes.size() != cardBytes)
        return false;

    @autoreleasepool
    {
        Header header{ version, uint32_t(full.width), uint32_t(full.height), uint32_t(url.size()), uint32_t(image.quality), {} };
        std::memcpy(header.key, url.data(), url.size());
        auto data = [NSMutableData dataWithCapacity:sizeof(header) + full.bytes.size() + cardBytes];
        [data appendBytes:&header length:sizeof(header)];
        [data appendBytes:full.bytes.data() length:full.bytes.size()];
        [data appendBytes:image.card.bytes.data() length:cardBytes];

        // Readers see either the entire previous photo or the new one. Only
        // writers serialize, on workers, when selecting the oldest slot.
        std::lock_guard lock(writeMutex);
        auto            oldest = fs::file_time_type::max();
        fs::path        target;
        for (int i = 0; i < slots; ++i)
        {
            auto            path = slotPath(directory, i);
            std::error_code error;
            auto            time = fs::last_write_time(path, error);
            if (error)
            {
                if (oldest != fs::file_time_type::min())
                    target = path;
                oldest = fs::file_time_type::min();
                continue;
            }
            if (!fs::is_regular_file(fs::symlink_status(path, error)))
                continue;
            std::ifstream file(path, std::ios::binary);
            Header        entry{};
            if (file.read(reinterpret_cast<char*>(&entry), sizeof(entry)) && matches(entry, url))
            {
                target = path;
                break;
            }
            if (time < oldest)
            {
                oldest = time;
                target = path;
            }
        }
        return !target.empty() && [data writeToFile:[NSString stringWithUTF8String:target.c_str()] atomically:YES];
    }
}
} // namespace ALLogin
