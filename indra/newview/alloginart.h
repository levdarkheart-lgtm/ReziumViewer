// Rezium Viewer, 2026. Licensed under the GNU LGPL version 2.1 only.
#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace ALLogin
{
struct Pixels
{
    int                  width{}, height{};
    std::vector<uint8_t> bytes;
};
enum class Quality : uint32_t
{
    Source,
    Resampled,
    SuperResolution
};
struct Photo
{
    Pixels  full;
    Pixels  card;
    Quality quality{ Quality::Source };
};

Photo  photo(std::span<const uint8_t> bytes);
void   prepareBackdrop(Photo& image);
Photo  cachedPhoto(const std::string& directory, const std::string& url);
bool   cachePhoto(const std::string& directory, const std::string& url, const Photo& image);
bool   reduceMotion();
Pixels symbol(const char* name);
Pixels rounded(int radius);
Pixels checkbox(bool checked);
Pixels primaryButton();
} // namespace ALLogin
