// Rezium Viewer, 2026. Licensed under the GNU LGPL version 2.1 only.
// Login artwork uses local macOS symbols and public destination JPEGs only.
#include "alloginart.h"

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
    Pixels out{width, height, std::vector<uint8_t>(width * height * 4)};
    CGColorSpaceRef space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef ctx = CGBitmapContextCreate(out.bytes.data(), width, height, 8, 4 * width, space,
                                             kCGImageAlphaPremultipliedLast);
    CGColorSpaceRelease(space);
    if (!ctx) return {};
    CGContextTranslateCTM(ctx, 0, height);
    CGContextScaleCTM(ctx, 1, -1);
    draw(ctx);
    CGContextRelease(ctx);
    for (size_t i = 0; i < out.bytes.size(); i += 4)
    {
        int alpha = out.bytes[i + 3];
        if (alpha && alpha != 255)
            for (int j = 0; j < 3; ++j)
                out.bytes[i+j] = std::min(255, out.bytes[i+j] * 255 / alpha);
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
}

Pixels rounded(int radius)
{
    int size = 2 * radius + 4;
    return bitmap(size, size, [=](CGContextRef context) {
        CGRect rect = CGRectMake(0, 0, size, size);
        clip(context, rect, radius);
        CGContextSetGrayFillColor(context, 1, 1);
        CGContextFillRect(context, rect);
    });
}

Pixels symbol(const char* name)
{
    NSImage* image = [NSImage imageWithSystemSymbolName:[NSString stringWithUTF8String:name]
                              accessibilityDescription:nil];
    if (!image) return {};
    auto result = bitmap(48, 48, [&](CGContextRef ctx) {
        [NSGraphicsContext saveGraphicsState];
        NSGraphicsContext.currentContext = [NSGraphicsContext graphicsContextWithCGContext:ctx flipped:NO];
        CGFloat scale = 48 / std::max(image.size.width, image.size.height);
        CGFloat w = image.size.width * scale, h = image.size.height * scale;
        [image drawInRect:NSMakeRect((48-w)/2, (48-h)/2, w, h)];
        [NSGraphicsContext restoreGraphicsState];
    });
    for (size_t i = 0; i < result.bytes.size(); i += 4)
        result.bytes[i] = result.bytes[i+1] = result.bytes[i+2] = 255;
    return result;
}

Photo photo(std::span<const uint8_t> jpeg)
{
    @autoreleasepool
    {
        if (jpeg.size() < 3 || jpeg.size() > 4 * 1024 * 1024 ||
            jpeg[0] != 0xff || jpeg[1] != 0xd8 || jpeg[2] != 0xff) return {};
        NSData* data = [NSData dataWithBytesNoCopy:const_cast<uint8_t*>(jpeg.data())
                                            length:jpeg.size() freeWhenDone:NO];
        CGImageSourceRef src = CGImageSourceCreateWithData((__bridge CFDataRef)data, nullptr);
        if (!src) return {};
        NSDictionary* options = @{
            (__bridge NSString*)kCGImageSourceCreateThumbnailFromImageAlways: @YES,
            (__bridge NSString*)kCGImageSourceCreateThumbnailWithTransform: @YES,
            (__bridge NSString*)kCGImageSourceThumbnailMaxPixelSize: @1280,
        };
        CGImageRef image = CGImageSourceCreateThumbnailAtIndex(src, 0, (__bridge CFDictionaryRef)options);
        CFRelease(src);
        if (!image) return {};
        int w = (int)CGImageGetWidth(image), h = (int)CGImageGetHeight(image);
        Photo result;
        if (w > 0 && h > 0 && w <= 1280 && h <= 1280)
        {
            result.full = bitmap(w, h, [&](CGContextRef context) {
                CGContextDrawImage(context, CGRectMake(0, 0, w, h), image);
            });
            result.card = bitmap(384, 224, [&](CGContextRef context) {
                clip(context, CGRectMake(0, 0, 384, 224), 17);
                CGFloat scale = std::max(384. / w, 224. / h);
                CGContextSetInterpolationQuality(context, kCGInterpolationHigh);
                CGContextDrawImage(context, CGRectMake((384-w*scale)/2, (224-h*scale)/2, w*scale, h*scale), image);
                CGContextSetGrayFillColor(context, 0.03, 0.82);
                CGContextFillRect(context, CGRectMake(0, 0, 384, 94));
            });
        }
        CGImageRelease(image);
        return result;
    }
}
}
