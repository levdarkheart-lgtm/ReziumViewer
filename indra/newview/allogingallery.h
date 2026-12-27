// Rezium Viewer, 2026. Licensed under the GNU LGPL version 2.1 only.
#pragma once

#include "llpanel.h"
#include <array>
#include <memory>

class LLButton;
class LLPanelLogin;

// Presentation only. The login panel continues to own all credential state,
// validation, callbacks, location selection and the default action.
class ALLoginGallery final : public LLPanel
{
public:
    AL_VIEW_TYPE(ALLoginGallery, LLPanel);
    explicit ALLoginGallery(LLPanelLogin& login);
    ~ALLoginGallery() override;
    void restoreForm();
    void draw() override;
    void reshape(S32 width, S32 height, bool called_from_parent = true) override;
    void arrange();
    LLUIImagePtr backdrop() const { return mCurrent; }

private:
    struct Session;
    struct Field
    {
        LLView* view;
        LLView* parent;
        LLRect  rect;
    };
    void styleForm(bool active);
    void browse(int category);
    void select(int index);
    void visit();
    void updateCards();
    void drawBackdrop();
    void drawGuide();
    void drawForm();
    void drawPrimary(LLButton* button);

    LLPanelLogin&            mLogin;
    std::shared_ptr<Session> mSession;
    std::vector<Field>       mFields;
    std::vector<std::string> mDescription;
    std::array<LLButton*, 5> mTabs{};
    std::array<LLButton*, 4> mCards{};
    LLButton *               mVisit{}, *mPrevious{}, *mNext{};
    LLRect                   mForm;
    int                      mColumns{}, mWidth{}, mMargin{}, mCardHeight{};
    const LLFontGL *         mSmall{}, *mBody{}, *mHeadline{}, *mTitle{}, *mBold{};
    LLUIImagePtr             mCurrent, mPreviousImage;
    F32                      mOffsetX{}, mOffsetY{}, mTransition{}, mMotionCheck{};
    bool                     mReduceMotion{};
    LLUIImagePtr             mGlass, mLight, mField, mShade, mPrimary, mChecked, mUnchecked;
    LLUIImagePtr             mPerson, mLock, mHouse, mGlobe, mArrow;
};
