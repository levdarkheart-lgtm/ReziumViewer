// Rezium Viewer, 2026. Licensed under the GNU LGPL version 2.1 only.
#pragma once

#include "lluiimage.h"
#include <string_view>

// The image keeps its full-resolution texture and clip coordinates. Buttons
// and layout code ask for logical dimensions. Restrict this to flat, local
// Studio artwork, leaving other skins, remote textures and nine-slices alone.
class ALRetinaIcon final : public LLUIImage
{
public:
    using LLUIImage::LLUIImage;
    static bool matches(std::string_view url)
    {
        return url.starts_with("file://") && url.ends_with("@2x.png") &&
               url.find("/textures/chrome/") != std::string_view::npos;
    }
    S32 getWidth() const override { return LLUIImage::getWidth() / 2; }
    S32 getHeight() const override { return LLUIImage::getHeight() / 2; }
};
