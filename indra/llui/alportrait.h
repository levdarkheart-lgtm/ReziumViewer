// Rezium Viewer, 2026. Licensed under the GNU LGPL version 2.1 only.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace ALPortrait
{
// Fetched icons otherwise get reduced to 32 pixels before upload.
// Request backing pixels at image assignment, never on every paint.
// Bound small UI thumbnails even at maximum UI zoom.
inline int pixels(int points, float scale)
{
    return std::clamp(static_cast<int>(std::ceil(points * scale)), 32, 128);
}

// Unit disc for small avatar photos. The final two triangles of each
// segment form a feathered rim. No per-avatar tessellation or mask image.
struct Point
{
    float x, y;
    bool outer;
};

inline constexpr unsigned sides = 32;
inline constexpr unsigned vertexCount = sides * 9;

inline const auto& triangles()
{
    static const auto mesh = []
    {
        std::array<Point, vertexCount> result{};
        auto direction = [](unsigned i)
        {
            const float a = (2.f * std::numbers::pi_v<float> / sides) * i;
            return Point{std::cos(a), std::sin(a), false};
        };
        for (unsigned i = 0; i < sides; ++i)
        {
            auto a = direction(i);
            auto b = direction((i + 1) % sides);
            auto* p = &result[9 * i];
            p[0] = {0, 0, false};
            p[1] = p[3] = p[6] = a;
            p[2] = p[8] = b;
            p[4] = {a.x, a.y, true};
            p[5] = p[7] = {b.x, b.y, true};
        }
        return result;
    }();
    return mesh;
}
}
