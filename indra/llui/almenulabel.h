// Rezium Viewer, 2026. Licensed under the GNU LGPL version 2.1 only.
#pragma once

#include "llfontfreetype.h"
#include "llfontgl.h"

// One baseline for the entire menu row. Center the flat capitals, leaving
// room for ascenders and descenders without moving individual words.
class ALMenuLabelMetrics
{
public:
    F32 baseline(const LLFontGL& font, S32 height)
    {
        if (mFont != &font || mGeneration != LLFontGL::sResolutionGeneration)
        {
            const auto* face = font.getFontFreetype();
            const auto* cap = face && face->faceHasGlyph('H')
                ? face->getGlyphInfo('H', EFontGlyphType::Unspecified) : nullptr;
            // Keep only the measurement. Glyph atlas entries can be evicted.
            mCapHeight = cap && cap->mYBearing > 0
                ? cap->mYBearing / LLFontGL::divisorY()
                : font.getAscenderHeight() - font.getDescenderHeight();
            mFont = &font;
            mGeneration = LLFontGL::sResolutionGeneration;
        }
        // The text renderer snaps the baseline once, in backing pixels.
        return .5f * (height - mCapHeight);
    }

private:
    const LLFontGL* mFont = nullptr;
    S32 mGeneration = -1;
    F32 mCapHeight = 0.f;
};
