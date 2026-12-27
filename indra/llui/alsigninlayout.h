// Rezium Viewer, 2026. Licensed under the GNU LGPL version 2.1 only.
#pragma once

#include "lltextbox.h"

// Use the authored one-line layout as the reference for every resize.
// Measuring after the width changes also handles localized status text.
class ALSignInLayout
{
public:
    explicit ALSignInLayout(LLView& card)
    :   mCard(card),
        mStatus(*card.getChild<LLTextBox>("progress_text")),
        mMeter(*card.getChildView("meter")),
        mFooter(*card.getChildView("panel_motd")),
        mMessage(*card.getChild<LLTextBox>("message_text")),
        mInitial(card.getRect()),
        mStatusHeight(mStatus.getRect().getHeight()),
        mFooterHeight(mFooter.getRect().getHeight()),
        mMeterBottom(mMeter.getRect().mBottom),
        mGap(mMeterBottom - mFooter.getRect().mTop)
    {}

    void arrange(S32 width, S32 height)
    {
        if (width <= 0 || height <= 0) return;
        const S32 w = llclamp(width - 32, 288, mInitial.getWidth());
        if (mCard.getRect().getWidth() != w)
        {
            mCard.reshape(w, mCard.getRect().getHeight());
        }

        const bool message = !mMessage.getText().empty();
        const S32 base = mInitial.getHeight() - (message ? 0 : mFooterHeight + mGap);
        const S32 available = llmax(0, height - 32 - base);
        const S32 extra = llclamp(mStatus.getTextPixelHeight() - mStatusHeight, 0, available);
        const S32 growth = message
            ? llclamp(mMessage.getTextPixelHeight() - mFooterHeight, 0, available - extra) : 0;
        const S32 h = base + extra + growth;

        // Leave the destination visible above the controls. Both the
        // percentage and Quit travel with the card, including on ultrawide.
        mCard.reshape(w, h);
        mCard.setOrigin((width - w) / 2, llmax(0, llmin(height / 8, height - h - 16)));
        const auto status = mStatus.getRect();
        mStatus.reshape(status.getWidth(), mStatusHeight + extra);
        mStatus.setOrigin(status.mLeft, status.mTop - mStatusHeight - extra);
        mFooter.setVisible(message);
        mFooter.reshape(mFooter.getRect().getWidth(), mFooterHeight + growth);
        mMeter.setOrigin(mMeter.getRect().mLeft, mMeterBottom + h - mInitial.getHeight() - extra);
    }

private:
    LLView& mCard;
    LLTextBox& mStatus;
    LLView& mMeter;
    LLView& mFooter;
    LLTextBox& mMessage;
    const LLRect mInitial;
    const S32 mStatusHeight, mFooterHeight, mMeterBottom, mGap;
};
