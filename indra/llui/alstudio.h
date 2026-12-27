// Rezium Viewer, 2026. Licensed under the GNU LGPL version 2.1 only.
#pragma once

#include "alviewertheme.h"
#include "lldir.h"
#include "llsd.h"

namespace ALViewerTheme
{
inline constexpr int buttonInset = 7;

inline bool active()
{
    return gDirUtilp && isStudio(gDirUtilp->getSkinFolder());
}

inline LLSD fontOverrides(LLSD fonts)
{
    if (active() && !fonts.has("SansSerifBase"))
    {
        fonts["SansSerifBase"] = "StudioText";
    }
    return fonts;
}

// Only for English strings supplied by static UI layouts. Dynamic window
// titles, usernames, inventory items, translated text and placeholders
// must pass through verbatim.
inline std::string heading(std::string text)
{
    if (text.empty() || text.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ 0123456789/&:$,") != std::string::npos)
    {
        return text;
    }
    for (size_t i = 0; i < text.size(); )
    {
        const auto end = text.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ", i);
        const auto word = std::string_view(text).substr(i, end - i);
        if (word != "IM" && word != "LSL" && word != "RLV" && word != "RGB" && word != "SLAPP")
        {
            for (size_t j = 1; j < word.size(); ++j)
            {
                text[i + j] += 'a' - 'A';
            }
        }
        if (end == std::string::npos) break;
        i = end + 1;
    }
    return text;
}
}
