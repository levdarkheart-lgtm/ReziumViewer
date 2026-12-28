// Rezium Viewer, 2026. Licensed under the GNU LGPL version 2.1 only.
#pragma once

#include "lltextbox.h"

// Studio sign-in sits on the destination photograph. Keep the meter on the
// same baseline as Quit and reserve the first announcement line below it so
// that changing the daily message does not move the controls.
class ALSignInLayout
{
public:
    explicit ALSignInLayout(LLView& group)
    :   mGroup(group),
        mBrand(*group.getChildView("brand")),
        mTitle(*group.getChildView("title_text")),
        mStatus(*group.getChild<LLTextBox>("progress_text")),
        mQuit(*group.getChildView("cancel_btn")),
        mMeter(*group.getChildView("meter")),
        mFooter(*group.getChildView("panel_motd")),
        mMessage(*group.getChild<LLTextBox>("message_text")),
        mWidth(group.getRect().getWidth()),
        mBrandSize(mBrand.getRect().getWidth()),
        mIndent(mTitle.getRect().mLeft),
        mStatusHeight(mStatus.getRect().getHeight()),
        mLineHeight(mFooter.getRect().getHeight())
    {}

    void arrange(S32 width, S32 height)
    {
        if (width <= 0 || height <= 0) return;
        const S32 w = llclamp(width - 32, 1, mWidth);
        const bool compact = w < 560;
        // Retain 224 points for localized headings at the smallest tested
        // width. Only the mark contracts, keeping the type at display size.
        const S32 mark = compact ? llclamp(w - 232, 56, 76) : mBrandSize;
        const S32 indent = compact ? mark + 8 : mIndent;
        const S32 meter_x = compact ? 0 : indent;
        const S32 quit_width = mQuit.getRect().getWidth();
        const S32 meter_width = llmax(1, w - meter_x - quit_width - (compact ? 16 : 40));
        const S32 text_width = compact ? llmax(1, w - indent) : meter_width;

        // Measure wrapped strings at their final width before moving anything.
        const bool message = !mMessage.getText().empty();
        mStatus.reshape(text_width, mStatusHeight);
        mFooter.reshape(w - meter_x, mLineHeight);
        const S32 status_top = mTitle.getRect().getHeight() + 8;
        const S32 status_height = llclamp(mStatus.getTextPixelHeight(), mStatusHeight,
            llmax(mStatusHeight, height - status_top - 80));
        const S32 baseline = status_top + status_height + (compact ? 26 : 20);
        const S32 footer_top = baseline + 26;
        const S32 footer_height = message ? llclamp(mMessage.getTextPixelHeight(), mLineHeight,
            llmax(mLineHeight, height - footer_top - 24)) : 0;
        const S32 h = message ? footer_top + footer_height : baseline + mQuit.getRect().getHeight() / 2;
        const S32 bottom = llclamp(height / 24, 20, 52);
        const S32 top = llmin(height - 8, bottom + footer_top + llmax(mLineHeight, footer_height));
        mGroup.reshape(w, h);
        mGroup.setOrigin((width - w) / 2, llmax(0, top - h));

        mBrand.reshape(mark, mark);
        mBrand.setOrigin(0, h - mark);
        mTitle.reshape(text_width, mTitle.getRect().getHeight());
        mTitle.setOrigin(indent, h - status_top + 4);
        mStatus.reshape(text_width, status_height);
        mStatus.setOrigin(indent, h - status_top - status_height);
        mMeter.reshape(meter_width, mMeter.getRect().getHeight());
        mMeter.setOrigin(meter_x, h - baseline - mMeter.getRect().getHeight() / 2);
        mQuit.setOrigin(w - quit_width, h - baseline - mQuit.getRect().getHeight() / 2);
        mFooter.setVisible(message);
        mFooter.reshape(w - meter_x, llmax(mLineHeight, footer_height));
        mFooter.setOrigin(meter_x, 0);
    }

    // Only shade the lower part of the photograph. Grow the fade with the
    // measured caption when a localized status or announcement wraps.
    S32 shadeHeight() const { return 2 * mGroup.getRect().mTop; }

private:
    LLView& mGroup;
    LLView& mBrand;
    LLView& mTitle;
    LLTextBox& mStatus;
    LLView& mQuit;
    LLView& mMeter;
    LLView& mFooter;
    LLTextBox& mMessage;
    const S32 mWidth, mBrandSize, mIndent, mStatusHeight, mLineHeight;
};
