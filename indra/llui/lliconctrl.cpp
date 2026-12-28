/**
 * @file lliconctrl.cpp
 * @brief LLIconCtrl base class
 *
 * $LicenseInfo:firstyear=2001&license=viewerlgpl$
 * Second Life Viewer Source Code
 * Copyright (C) 2010, Linden Research, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation;
 * version 2.1 of the License only.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
 *
 * Linden Research, Inc., 945 Battery Street, San Francisco, CA  94111  USA
 * $/LicenseInfo$
 */

#include "linden_common.h"

#include "lliconctrl.h"
#include "alportrait.h"
#include "llrender.h"
#include "lltexture.h"

// Linden library includes

// Project includes
#include "llcontrol.h"
#include "llui.h"
#include "lluictrlfactory.h"
#include "lluiimage.h"
#include "llwindow.h"

#include "llgltexture.h"
#include "llimagegl.h"

static LLDefaultChildRegistry::Register<LLIconCtrl> r("icon");

LLIconCtrl::Params::Params()
:   image("image_name"),
    color("color"),
// [SL:KB] - Patch: Control-IconCtrl | Checked: Catznip-3.6
    commit_on_click("commit_on_click", false),
// [/SL:KB]
    use_draw_context_alpha("use_draw_context_alpha", true),
    interactable("interactable", false),
    scale_image("scale_image"),
    min_width("min_width", 0),
    min_height("min_height", 0)
{}

LLIconCtrl::LLIconCtrl(const LLIconCtrl::Params& p)
:   LLUICtrl(p),
    mColor(p.color()),
    mImagep(p.image),
    mUseDrawContextAlpha(p.use_draw_context_alpha),
    mInteractable(p.interactable),
    mPriority(0),
    mMinWidth(p.min_width),
    mMinHeight(p.min_height),
    mMaxWidth(0),
    mMaxHeight(0)
{
    if (mImagep.notNull())
    {
        LLUICtrl::setValue(mImagep->getName());
    }

// [SL:KB] - Patch: Control-IconCtrl | Checked: Catznip-3.6
    if (p.commit_on_click)
    {
        // There's several ways we can do this but this just seems like the easiest
        setMouseDownCallback(boost::bind(&LLIconCtrl::onCommit, this));
    }
// [/SL:KB]
}

LLIconCtrl::~LLIconCtrl()
{
    mImagep = NULL;
}


namespace
{
// Remote portraits and the bundled generic silhouettes are standalone
// images. Keep all other icons (including chat system symbols) on the
// normal LLUIImage path, which also handles atlases and nine-slice art.
bool drawPortrait(const LLUIImage& photo, const LLRect& rect, const LLColor4& color)
{
    const auto& texture = photo.getImage();
    if (!texture) return false;
    const auto* backing = texture->getGLTexture();
    if (!backing || !backing->getHasGPUTexture())
    {
        // Preserve the texture slot's revival order even while drawing
        // the local placeholder. Keep the requested image on the control.
        texture->forceImmediateUpdate();
        texture->setActive();
        backing = texture->getGLTexture();
        if (!backing || !backing->getHasGPUTexture())
        {
            if (const auto fallback = LLUI::getUIImage("StudioPortrait"))
            {
                fallback->draw(rect, color);
                return true;
            }
            return false;
        }
    }
    if (texture->getWidth(0) <= 0 || texture->getHeight(0) <= 0) return false;
    const F32 w = photo.getWidth(), h = photo.getHeight();
    if (w <= 0.f || h <= 0.f) return false;

    const auto scale = gGL.getUIScale();
    const auto offset = gGL.getUITranslation().scaledVec(scale);
    const F32 rx = .5f * ll_round(rect.getWidth() * scale.mV[VX]);
    const F32 ry = .5f * ll_round(rect.getHeight() * scale.mV[VY]);
    const F32 radius = llmin(rx, ry);
    if (radius < 2.f) return false;

    // Fill a centred square without distorting non-square photos. Local
    // icons can have power-of-two padding at the top or right.
    const F32 u = .5f * w / texture->getWidth(0);
    const F32 v = .5f * h / texture->getHeight(0);
    const F32 du = u * llmin(w, h) / (w * radius);
    const F32 dv = v * llmin(w, h) / (h * radius);
    const LLColor4U tint = color;
    LLColor4U clear = tint;
    clear.mV[VALPHA] = 0;

    const auto& mesh = ALPortrait::triangles();
    constexpr S32 count = ALPortrait::vertexCount;
    static thread_local LLVector4a positions[count];
    static thread_local LLVector2 uv[count];
    static thread_local LLColor4U colors[count];
    for (S32 i = 0; i < count; ++i)
    {
        const auto& vertex = mesh[i];
        const F32 r = vertex.outer ? radius : radius - 1.25f;
        positions[i].set(offset.mV[VX] + rx + vertex.x * r,
                         offset.mV[VY] + ry + vertex.y * r, 0.f);
        uv[i].set(u + vertex.x * r * du, v + vertex.y * r * dv);
        colors[i] = vertex.outer ? clear : tint;
    }

    gGL.getTextureSlot(0)->bindSampled(texture.get(), ALSamplers::BilinearClamp);
    gGL.begin(LLRender::TRIANGLES);
    gGL.vertexBatchPreTransformed(positions, uv, colors, count);
    gGL.end();
    return true;
}
}

void LLIconCtrl::draw()
{
    if( mImagep.notNull() )
    {
        const F32 alpha = mUseDrawContextAlpha ? getDrawContext().mAlpha : getCurrentTransparency();
        const LLColor4 color = mColor.get() % alpha;
        if (!mCircularPortrait || ((getRect().getWidth() > 64 || getRect().getHeight() > 64) &&
                                   getName() != "2nd_life_pic") ||
            !(getValue().isUUID() || mImagep->getName().starts_with("Generic_")) ||
            !drawPortrait(*mImagep, getLocalRect(), color))
        {
            mImagep->draw(getLocalRect(), color);
        }
    }

    LLUICtrl::draw();
}

bool LLIconCtrl::handleHover(S32 x, S32 y, MASK mask)
{
    if (mInteractable && getEnabled())
    {
        getWindow()->setCursor(UI_CURSOR_HAND);
        return true;
    }
    return LLUICtrl::handleHover(x, y, mask);
}

void LLIconCtrl::onVisibilityChange(bool new_visibility)
{
    LLUICtrl::onVisibilityChange(new_visibility);
    if (mPriority == LLGLTexture::BOOST_ICON)
    {
        if (new_visibility)
        {
            loadImage(getValue(), mPriority);
        }
        else
        {
            mImagep = nullptr;
        }
    }
}

// virtual
// value might be a string or a UUID
void LLIconCtrl::setValue(const LLSD& value)
{
    setValue(value, mPriority);
}

void LLIconCtrl::setValue(const LLSD& value, S32 priority)
{
    LLSD tvalue(value);
    if (value.isString() && LLUUID::validate(value.asString()))
    {
        //RN: support UUIDs masquerading as strings
        tvalue = LLSD(LLUUID(value.asString()));
    }
    LLUICtrl::setValue(tvalue);

    loadImage(tvalue, priority);
}

void LLIconCtrl::loadImage(const LLSD& tvalue, S32 priority)
{
    if(mPriority == LLGLTexture::BOOST_ICON && !getVisible()) return;

    if (tvalue.isUUID())
    {
        mImagep = LLUI::getUIImageByID(tvalue.asUUID(), priority);
    }
    else
    {
        mImagep = LLUI::getUIImage(tvalue.asString(), priority);
    }

    if (mCircularPortrait && priority == LLGLTexture::BOOST_ICON && tvalue.isUUID() &&
        mImagep && mImagep->getImage() && getRect().getWidth() <= 64 && getRect().getHeight() <= 64)
    {
        const auto& scale = LLUI::getScaleFactor();
        const S32 side = llmin(getRect().getWidth(), getRect().getHeight());
        if (side > 0)
        {
            const S32 pixels = ALPortrait::pixels(side, llmax(scale.mV[VX], scale.mV[VY]));
            mImagep->getImage()->setKnownDrawSize(pixels, pixels);
        }
    }

    if(mImagep.notNull()
        && mImagep->getImage().notNull()
        && mMinWidth
        && mMinHeight)
    {
        S32 desired_draw_width = llmax(mMinWidth, mImagep->getWidth());
        S32 desired_draw_height = llmax(mMinHeight, mImagep->getHeight());
        if (mMaxWidth && mMaxHeight)
        {
            desired_draw_width = llmin(desired_draw_width, mMaxWidth);
            desired_draw_height = llmin(desired_draw_height, mMaxHeight);
        }

        mImagep->getImage()->setKnownDrawSize(desired_draw_width, desired_draw_height);
    }
}

std::string LLIconCtrl::getImageName() const
{
    if (getValue().isString())
        return getValue().asString();
    else
        return std::string();
}


