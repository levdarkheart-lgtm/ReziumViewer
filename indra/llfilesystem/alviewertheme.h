// Rezium Viewer, 2026. Licensed under the GNU LGPL version 2.1 only.
#pragma once

#include <string_view>

// The saved preference is the next launch's selection. The LLDir search
// path, fonts and loaded UI resources always describe the current launch.
namespace ALViewerTheme
{
inline constexpr char classic[] = "default";
inline constexpr char graphite[] = "studio";
inline constexpr char midnight[] = "studio_midnight";

constexpr bool isStudio(std::string_view name)
{
    return name == graphite || name == midnight;
}

constexpr const char* selection(bool studio, bool blue)
{
    return !studio ? classic : blue ? midnight : graphite;
}
}
