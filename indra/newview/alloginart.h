// Rezium Viewer, 2026. Licensed under the GNU LGPL version 2.1 only.
#pragma once

#include <cstdint>
#include <span>
#include <vector>

namespace ALLogin
{
struct Pixels
{
    int                  width{}, height{};
    std::vector<uint8_t> bytes;
};
struct Photo
{
    Pixels full;
    Pixels card;
};

Photo  photo(std::span<const uint8_t> bytes);
Pixels symbol(const char* name);
Pixels rounded(int radius);
Pixels checkbox(bool checked);
Pixels primaryButton();
} // namespace ALLogin
