/**
 * @file llfloaterprofiletexture.cpp
 * @brief LLFloaterProfileTexture class implementation
 *
 * $LicenseInfo:firstyear=2022&license=viewerlgpl$
 * Second Life Viewer Source Code
 * Copyright (C) 2022, Linden Research, Inc.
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

#include "llviewerprecompiledheaders.h"

#include "llfloaterprofiletexture.h"

#include "alstudio.h"
#include "llavatarnamecache.h"
#include "llbutton.h"
#include "lltextbox.h"
#include "rlvactions.h"
#include "llfloaterreg.h"
#include "llpreview.h" // fors constants
#include "llprofileimagectrl.h"
#include "lltrans.h"
#include "llviewercontrol.h"
#include "llviewertexture.h"
#include "llviewertexturelist.h"

#if 0 // Alchemy: Moved to standalone handler in llprofileimagectrl.cpp
 //////////////////////////////////////////////////////////////////////////
 // LLProfileImageCtrl
 //////////////////////////////////////////////////////////////////////////

static LLDefaultChildRegistry::Register<LLProfileImageCtrl> r("profile_image");

LLProfileImageCtrl::LLProfileImageCtrl(const LLProfileImageCtrl::Params& p)
    : LLIconCtrl(p)
    , mImage(NULL)
    , mImageOldBoostLevel(LLGLTexture::BOOST_NONE)
    , mWasNoDelete(false)
    , mImageLoadedSignal(NULL)
{
}

LLProfileImageCtrl::~LLProfileImageCtrl()
{
    LLLoadedCallbackEntry::cleanUpCallbackList(&mCallbackTextureList);
    releaseTexture();

    delete mImageLoadedSignal;
}

void LLProfileImageCtrl::releaseTexture()
{
    if (mImage.notNull())
    {
        mImage->setBoostLevel(mImageOldBoostLevel);
        if (!mWasNoDelete)
        {
            // In most cases setBoostLevel marks images as NO_DELETE
            mImage->forceActive();
        }
        mImage = NULL;
    }
}

void LLProfileImageCtrl::setValue(const LLSD& value)
{
    LLUUID id = value.asUUID();
    setImageAssetId(id);
    if (id.isNull())
    {
        LLIconCtrl::setValue("Generic_Person_Large", LLGLTexture::BOOST_UI);
    }
    else
    {
        // called second to not change priority before it gets saved to mImageOldBoostLevel
        LLIconCtrl::setValue(value, LLGLTexture::BOOST_PREVIEW);
    }
}

void LLProfileImageCtrl::draw()
{
    if (mImage.notNull())
    {
        // Pump the texture priority
        mImage->addTextureStats(MAX_IMAGE_AREA);
        mImage->setKnownDrawSize(LLViewerTexture::MAX_IMAGE_SIZE_DEFAULT, LLViewerTexture::MAX_IMAGE_SIZE_DEFAULT);
    }
    LLIconCtrl::draw();
}

boost::signals2::connection LLProfileImageCtrl::setImageLoadedCallback(const image_loaded_signal_t::slot_type& cb)
{
    if (!mImageLoadedSignal) mImageLoadedSignal = new image_loaded_signal_t();

    return mImageLoadedSignal->connect(cb);
}

void LLProfileImageCtrl::setImageAssetId(const LLUUID& asset_id)
{
    if (mImageID == asset_id)
    {
        return;
    }

    releaseTexture();

    mImageID = asset_id;
    if (mImageID.notNull())
    {
        mImage = LLViewerTextureManager::getFetchedTexture(mImageID, FTT_DEFAULT, MIPMAP_YES, LLGLTexture::BOOST_NONE, LLViewerTexture::LOD_TEXTURE);
        mWasNoDelete = mImage->getTextureState() == LLGLTexture::NO_DELETE;
        mImageOldBoostLevel = mImage->getBoostLevel();
        mImage->setBoostLevel(LLGLTexture::BOOST_PREVIEW);
        mImage->setKnownDrawSize(LLViewerTexture::MAX_IMAGE_SIZE_DEFAULT, LLViewerTexture::MAX_IMAGE_SIZE_DEFAULT);
        mImage->forceToSaveRawImage(0);

        if ((mImage->getFullWidth() * mImage->getFullHeight()) == 0)
        {
            mImage->setLoadedCallback(LLProfileImageCtrl::onImageLoaded,
                                      0, true, false, new LLHandle<LLUICtrl>(getHandle()), &mCallbackTextureList);
        }
        else
        {
            onImageLoaded(true, mImage);
        }
    }
}

void LLProfileImageCtrl::onImageLoaded(bool success, LLViewerFetchedTexture* img)
{
    if (mImageLoadedSignal)
    {
        (*mImageLoadedSignal)(success, img);
    }
}

// static
void LLProfileImageCtrl::onImageLoaded(bool success,
                                          LLViewerFetchedTexture* src_vi,
                                          LLImageRaw* src,
                                          LLImageRaw* aux_src,
                                          S32 discard_level,
                                          bool final,
                                          void* userdata)
{
    if (!userdata) return;

    LLHandle<LLUICtrl>* handle = (LLHandle<LLUICtrl>*)userdata;

    if (!handle->isDead())
    {
        LLProfileImageCtrl* caller = static_cast<LLProfileImageCtrl*>(handle->get());
        if (caller && caller->mImageLoadedSignal)
        {
            (*caller->mImageLoadedSignal)(success, src_vi);
        }
    }

    if (final || !success)
    {
        delete handle;
    }
}
#endif // 0

//////////////////////////////////////////////////////////////////////////
// LLFloaterProfileTexture
 //////////////////////////////////////////////////////////////////////////

LLFloaterProfileTexture::LLFloaterProfileTexture(LLView* owner)
    : LLFloater(LLSD())
    , mLastHeight(0)
    , mLastWidth(0)
    , mOwnerHandle(owner->getHandle())
    , mContextConeOpacity(0.f)
    , mCloseButton(NULL)
    , mProfileIcon(NULL)
{
    buildFromFile("floater_profile_texture.xml");
}

LLFloaterProfileTexture::~LLFloaterProfileTexture()
{
}

// virtual
bool LLFloaterProfileTexture::postBuild()
{
    mProfileIcon = getChild<LLProfileImageCtrl>("profile_pic");
    mProfileIcon->setImageLoadedCallback([this](bool success, LLViewerFetchedTexture* imagep) {onImageLoaded(success, imagep); });

    if (ALViewerTheme::active())
    {
        mPhotoFrame = findChild<LLPanel>("photo_frame");
        if (!mPhotoFrame) return false;
        fitPhoto();
        return true; // Studio uses the standard title bar close control.
    }

    mCloseButton = getChild<LLButton>("close_btn");
    mCloseButton->setCommitCallback([this](LLUICtrl*, void*) { closeFloater(); }, nullptr);

    return true;
}

// virtual
void LLFloaterProfileTexture::reshape(S32 width, S32 height, bool called_from_parent)
{
    LLFloater::reshape(width, height, called_from_parent);
    if (mPhotoFrame) fitPhoto();
}

void LLFloaterProfileTexture::fitPhoto()
{
    const LLRect frame = mPhotoFrame->getLocalRect();
    if (frame.isEmpty()) return;
    const S32 w = llmax(1, mLastWidth);
    const S32 h = llmax(1, mLastHeight);
    const F32 scale = llmin(F32(frame.getWidth()) / w, F32(frame.getHeight()) / h);
    const S32 width = llmax(1, ll_round(w * scale));
    const S32 height = llmax(1, ll_round(h * scale));
    LLRect rect;
    rect.setLeftTopAndSize((frame.getWidth() - width) / 2, (frame.getHeight() + height) / 2, width, height);
    mProfileIcon->setShape(rect);
}

void LLFloaterProfileTexture::updateUploader()
{
    mUploaderConnection.disconnect();
    mShowUploader = mUploader.notNull() && RlvActions::canShowName(RlvActions::SNC_DEFAULT, mUploader);

    // Keep a useful fallback while the name resolves, or when it is hidden.
    const bool known = mLastWidth > 0 && mLastHeight > 0;
    getChild<LLTextBox>("source_label")->setText(known ? getString("dimensions_label") : std::string());
    getChild<LLTextBox>("source_value")->setText(known ? llformat("%d × %d", mLastWidth, mLastHeight) : std::string());
    if (!mShowUploader) return;

    mUploaderConnection = LLAvatarNameCache::get(mUploader,
        [this](const LLUUID& id, const LLAvatarName& name)
        {
            if (id != mUploader || !RlvActions::canShowName(RlvActions::SNC_DEFAULT, id)) return;
            const auto full_name = name.getCompleteName();
            if (full_name.empty()) return;
            getChild<LLTextBox>("source_label")->setText(getString("uploader_label"));
            getChild<LLTextBox>("source_value")->setText(full_name);
        });
}

void LLFloaterProfileTexture::updatePhotoInfo(LLViewerFetchedTexture* image)
{
    mInfoDiscard = image ? image->getDiscardLevel() : -1;
    mUploader = image ? image->getUploader() : LLUUID::null;
    updateUploader();

    // The texture upload is independent of the profile owner and of when
    // they selected this photo. Neither value is required to be present.
    std::string date;
    if (image)
    {
        const LLDate uploaded = image->getUploadTime();
        if (uploaded.secondsSinceEpoch() > 0. && uploaded <= LLDate::now())
        {
            // The inherited date parser normalizes invalid fields. Require
            // the UTC stamp to round-trip to the original texture metadata.
            const std::string fields = "&" + image->getComment() + "&";
            if (fields.find("&z=" + uploaded.toHTTPDateString("%Y%m%d%H%M%S") + "&") != std::string::npos)
            {
                date = uploaded.toHTTPDateString(getString("date_format"));
            }
        }
    }
    getChild<LLTextBox>("date_value")->setText(date);
    getChildView("date_label")->setVisible(!date.empty());
    getChildView("date_value")->setVisible(!date.empty());
}

// It takes a while until we get height and width information.
// When we receive it, reshape the window accordingly.
void LLFloaterProfileTexture::updateDimensions()
{
    LLPointer<LLViewerFetchedTexture> image = mProfileIcon->getImage();
    if (image.isNull())
    {
        return;
    }
    if ((image->getFullWidth() * image->getFullHeight()) == 0)
    {
        return;
    }

    S32 img_width = image->getFullWidth();
    S32 img_height = image->getFullHeight();

    if (mPhotoFrame)
    {
        const bool changed = mLastHeight != img_height || mLastWidth != img_width;
        mLastHeight = img_height;
        mLastWidth = img_width;
        updatePhotoInfo(image.get());
        if (changed) fitPhoto();
        return;
    }

    mLastHeight = img_height;
    mLastWidth = img_width;

    LLRect old_floater_rect = getRect();
    LLRect old_image_rect = mProfileIcon->getRect();
    S32 width = old_floater_rect.getWidth() - old_image_rect.getWidth() + mLastWidth;
    S32 height = old_floater_rect.getHeight() - old_image_rect.getHeight() + mLastHeight;

    const F32 MAX_DIMENTIONS = 512; // most profiles are supposed to be 256x256

    S32 biggest_dim = llmax(width, height);
    if (biggest_dim > MAX_DIMENTIONS)
    {
        F32 scale_down = MAX_DIMENTIONS / (F32)biggest_dim;
        width = (S32)(width * scale_down);
        height = (S32)(height * scale_down);
    }

    //reshape floater
    reshape(width, height);

    gFloaterView->adjustToFitScreen(this, false);
}

void LLFloaterProfileTexture::draw()
{
    if (mPhotoFrame)
    {
        // Cached dimensions can precede the decoded texture comment.
        const auto image = mProfileIcon->getImage();
        if (image && image->getDiscardLevel() >= 0 && image->getDiscardLevel() != mInfoDiscard)
        {
            updateDimensions();
        }
        else if (mUploader.notNull() && mShowUploader != RlvActions::canShowName(RlvActions::SNC_DEFAULT, mUploader))
        {
            updateUploader();
        }
    }

    // drawFrustum
    LLView *owner = mOwnerHandle.get();
    static LLCachedControl<F32> max_opacity(gSavedSettings, "PickerContextOpacity", 0.4f);
    drawConeToOwner(mContextConeOpacity, max_opacity, owner);

    LLFloater::draw();
}

void LLFloaterProfileTexture::onOpen(const LLSD& key)
{
    if (mCloseButton) mCloseButton->setFocus(true);
}

void LLFloaterProfileTexture::resetAsset()
{
    if (mPhotoFrame)
    {
        mLastWidth = mLastHeight = 0;
        updatePhotoInfo(nullptr);
        fitPhoto();
    }
    mProfileIcon->setValue(LLUUID::null);
}
void LLFloaterProfileTexture::loadAsset(const LLUUID &image_id)
{
    if (mPhotoFrame && mProfileIcon->getImageAssetId() != image_id)
    {
        mLastWidth = mLastHeight = 0;
        updatePhotoInfo(nullptr);
        fitPhoto();
    }
    mProfileIcon->setValue(image_id);
    if (!mPhotoFrame) updateDimensions();
}

void LLFloaterProfileTexture::onImageLoaded(bool success, LLViewerFetchedTexture* imagep)
{
    if (mPhotoFrame && imagep != mProfileIcon->getImage().get()) return;
    if (success)
    {
        updateDimensions();
    }
}
