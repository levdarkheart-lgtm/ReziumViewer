// Rezium Viewer, 2026. Licensed under the GNU LGPL version 2.1 only.
#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ALLogin
{
struct Place
{
    std::string        name;
    std::string        description;
    std::string        image;
    std::string        region;
    int                x{}, y{}, z{};
    std::optional<int> population;
};

std::vector<Place> destinations(std::string_view json);
std::optional<int> inworld(std::string_view xml);

struct Layout
{
    int margin, formWidth, formHeight, guideWidth, columns, cardHeight;
    // Bottom edges relative to the form. Leave room for both remember
    // controls and the start-location caption, even with a grid selector.
    int fieldHeight, sign, connect, server, location, password, username;
};
Layout layout(int width, int height, bool grid);
} // namespace ALLogin
