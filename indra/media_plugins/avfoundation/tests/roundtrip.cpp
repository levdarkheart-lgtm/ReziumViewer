// SPDX-License-Identifier: LGPL-2.1-only
// Exercise the real media parent, shared segment and native texture upload.
// The loopback server and deterministic clips are supplied by playback.py.
#include "linden_common.h"
#include "llcommon.h"
#include "llevents.h"
#include "llframetimer.h"
#include "llpluginclassmedia.h"
#include "llpluginprocessparent.h"
#include "alrendercapabilities.h"
#include "llgl.h"
#include "llimagegl.h"
#include "llrender.h"
#include "almetaldevice.h"
#include "almetalresource.h"
#include <chrono>
#include <filesystem>
#include <thread>

namespace
{
using namespace std::chrono_literals;

void pump()
{
    LLFrameTimer::updateFrameTime();
    LLFrameTimer::updateFrameCount();
    LLEventPumps::instance().obtain("mainloop").post(LLSD());
    std::this_thread::sleep_for(4ms);
}

bool upload(ALMetalDevice& device, LLPluginClassMedia& media)
{
    const int width = media.getWidth(), height = media.getHeight();
    const int tw = media.getTextureWidth(), th = media.getTextureHeight();
    if (width != 320 || height != 192 || !media.getBitsData() || media.getTextureDepth() != 4 ||
        tw < width || th < height || tw > 1024 || th > 1024) return false;

    LLPointer<LLImageGL> image = new LLImageGL(tw, th, 4, false);
    image->setNeedsAlphaAndPickMask(false);
    image->setExplicitFormat(media.getTextureFormatInternal(), media.getTextureFormatPrimary(),
                             media.getTextureFormatType(), media.getTextureFormatSwapBytes());
    std::vector<U8> bytes(tw * th * 4);
    if (!image->createMetalTexture(0, bytes.data())) return false;
    LLPointer<LLImageRaw> raw = new LLImageRaw(media.getBitsData(), width, height, 4, true);
    bool ok = image->uploadMetalImage(raw.get());
    raw->releaseData();
    media.resetDirty();
    auto* texture = image->getMetalTexture();
    std::string error;
    if (!ok || !texture || !texture->readbackRGB8(device, 0, 0, {}, bytes.data(), tw * 3, &error))
    {
        std::cerr << "Upload/readback failed " << error << std::endl;
        return false;
    }
    const size_t top = (height - 1) * tw * 3;
    std::cout << "Metal texture " << tw << "x" << th << " first/last rows "
              << int(bytes[0]) << "," << int(bytes[2]) << " / "
              << int(bytes[top]) << "," << int(bytes[top + 2]) << std::endl;
    return bytes[0] <= 12 && bytes[2] >= 240 && bytes[top] >= 240 && bytes[top + 2] <= 12;
}

bool play(ALMetalDevice& device, const std::filesystem::path& path, const std::string& base)
{
    LLPluginClassMediaOwner owner;
    LLPluginClassMedia media(&owner);
    media.setSize(320, 192);
    if (!media.init(path.string(), path.parent_path().string(), path.filename().string(), false) ||
        !media.isNativeVideo()) return false;
    media.setPriority(LLPluginClassMedia::PRIORITY_HIGH);
    media.setVolume(0);
    bool recovered = false;
    media.loadURI(base + "/invalid.mp4");
    media.start();
    const auto deadline = std::chrono::steady_clock::now() + 10s;
    int count = 0;
    while (std::chrono::steady_clock::now() < deadline)
    {
        pump();
        media.idle();
        if (media.isPluginExited()) return false;
        if (media.mediaFailure() != LLPluginClassMedia::MediaFailure::NONE)
        {
            if (recovered || count || media.mediaFailure() != LLPluginClassMedia::MediaFailure::UNSUPPORTED)
                return false;
            media.loadURI(base + "/test.mp4");
            if (media.mediaFailure() != LLPluginClassMedia::MediaFailure::NONE) return false;
            media.start();
            recovered = true;
        }
        if (media.textureValid() && media.getDirty())
        {
            if (!recovered || !upload(device, media)) return false;
            if (++count == 2) return true;
        }
    }
    std::cerr << "Timed out waiting for media" << std::endl;
    return false;
}
}

int main(int argc, char** argv)
{
    if (argc != 3) return 2;
    LLCommon::initClass();
    std::string error;
    auto device = ALMetalDevice::create(&error);
    if (!device) { std::cerr << error << std::endl; return 2; }
    gRenderCapabilities.initializeMetal(device->info());
    LLImageGL::setMetalDevice(device.get());
    LLImageGL::setMetalTextureAuthority(true);
    bool ok = play(*device, argv[1], argv[2]);
    for (int i = 0; i < 100; ++i) pump();
    LLPluginProcessParent::shutdown();
    LLImageGL::setMetalTextureAuthority(false);
    LLImageGL::setMetalDevice(nullptr);
    device.reset();
    LLCommon::cleanupClass();
    if (ok) std::cout << "PASS native media error recovery and Metal readback" << std::endl;
    return ok ? 0 : 1;
}
