// Rezium Viewer, 2026. Licensed under the GNU LGPL version 2.1 only.
#include "llviewerprecompiledheaders.h"
#include "allogingallery.h"

#include "alloginart.h"
#include "allogindata.h"
#include "llbutton.h"
#include "llcombobox.h"
#include "llcorehttputil.h"
#include "llfontregistry.h"
#include "lllineeditor.h"
#include "llpanellogin.h"
#include "llslurl.h"
#include "llstartup.h"
#include "lltextbox.h"
#include "lluicolortable.h"
#include "lluictrlfactory.h"
#include "llviewernetwork.h"
#include "llviewertexture.h"
#include "llweb.h"
#include "workqueue.h"
#include <ctime>

namespace
{
using Adapter = LLCoreHttpUtil::HttpCoroutineAdapter;
using namespace ALLogin;
const LLColor4 white(1.f, 1.f, 1.f, 1.f);
const LLColor4 secondary(.82f, .89f, 1.f, 1.f);

LLUIImagePtr uiImage(const Pixels& pixels, int radius = 0)
{
    if (pixels.bytes.empty())
        return {};
    LLPointer<LLImageRaw> raw   = new LLImageRaw(pixels.bytes.data(), pixels.width, pixels.height, 4);
    LLUIImagePtr          image = new LLUIImage("login", LLViewerTextureManager::getLocalTexture(raw.get(), false));
    if (radius)
    {
        F32 edge = F32(radius + 1) / pixels.width;
        image->setScaleRegion({ edge, 1 - edge, 1 - edge, edge });
    }
    return image;
}

LLUIImagePtr shade()
{
    Pixels pixels{ 1, 128, {} };
    for (int i = 0; i < pixels.height; ++i)
    {
        float y     = i / 127.f;
        float alpha = std::max(0.f, 1.f - y / .70f) * .96f + std::max(0.f, (y - .58f) / .42f) * .88f;
        pixels.bytes.insert(pixels.bytes.end(), { 3, 10, 25, U8(255 * alpha) });
    }
    return uiImage(pixels);
}

LLRect box(int x, int y, int w, int h)
{ return LLRect(x, y + h, x + w, y); }

void drawLabel(const LLFontGL* font, const std::string& value, int x, int y, int width, const LLColor4& color = white,
               LLFontGL::HAlign alignment = LLFontGL::LEFT)
{
    font->renderUTF8(value, 0, F32(x), F32(y), color, alignment, LLFontGL::VCENTER, LLFontGL::NORMAL, LLFontGL::DROP_SHADOW_SOFT, S32_MAX,
                     width, nullptr, true);
}

LLButton* action(LLPanel& parent, const std::string& name, std::function<void()> callback)
{
    LLButton::Params p;
    p.name(name);
    p.hover_hand_cursor(true);
    p.label("");
    p.hover_glow_amount(0.f);
    p.pad_bottom(0);
    LLButton* button = LLUICtrlFactory::create<LLButton>(p);
    auto      clear  = LLUI::getUIImage("Transparent");
    button->setImageUnselected(clear);
    button->setImageSelected(clear);
    button->setImageDisabled(clear);
    button->setImagePressed(clear);
    button->setClickedCallback([callback](LLUICtrl*, const LLSD&) { callback(); });
    parent.addChild(button);
    return button;
}

std::string grouped(int value)
{
    auto text = std::to_string(value);
    for (int i = int(text.size()) - 3; i > 0; i -= 3)
        text.insert(i, ",");
    return text;
}

std::string_view bytes(const LLSD::Binary& data)
{ return { reinterpret_cast<const char*>(data.data()), data.size() }; }

// A request lives only as long as its screen or visible card. No viewer
// identity, credentials or location data enter these public GETs.
struct Request
{
    std::weak_ptr<Adapter> current;
    ~Request()
    {
        if (auto adapter = current.lock())
            adapter->cancelSuspendedOperation();
    }

    void get(std::string url, std::function<void(const LLSD::Binary&)> done)
    {
        auto adapter = std::make_shared<Adapter>("LoginGallery", LLCore::HttpRequest::DEFAULT_POLICY_ID, Adapter::Destination::Outside);
        current      = adapter;
        LLCoros::instance().launch("LoginGallery",
                                   [adapter, url = std::move(url), done = std::move(done)]()
                                   {
                                       auto options = std::make_shared<LLCore::HttpOptions>();
                                       options->setSSLVerifyPeer(true);
                                       options->setSSLVerifyHost(true);
                                       options->setFollowRedirects(false);
                                       options->setRetries(0);
                                       options->setTimeout(10);
                                       options->setTransferTimeout(15);
                                       auto headers = std::make_shared<LLCore::HttpHeaders>();
                                       headers->append(HTTP_OUT_HEADER_ACCEPT, "*/*");
                                       auto result =
                                           adapter->getRawAndSuspend(std::make_shared<LLCore::HttpRequest>(), url, options, headers);
                                       if (Adapter::getStatusFromLLSD(result[Adapter::HTTP_RESULTS]))
                                           done(result[Adapter::HTTP_RESULTS_RAW].asBinary());
                                       else
                                           done({});
                                   });
    }
};

struct Picture
{
    Request      request;
    LLUIImagePtr full, card;
};

std::shared_ptr<Picture> loadPicture(const std::string& url)
{
    auto picture = std::make_shared<Picture>();
    if (!url.empty())
    {
        picture->request.get(url,
                             [weak = std::weak_ptr(picture)](const LLSD::Binary& body)
                             {
                                 if (weak.expired() || body.empty() || body.size() > 4 * 1024 * 1024)
                                     return;
                                 auto main   = LL::WorkQueue::getInstance("mainloop");
                                 auto worker = LL::WorkQueue::getInstance("General");
                                 if (!main || !worker)
                                     return;
                                 main->postTo(
                                     worker, [body] { return photo(body); },
                                     [weak](Photo decoded)
                                     {
                                         if (auto image = weak.lock())
                                         {
                                             image->full = uiImage(decoded.full);
                                             image->card = uiImage(decoded.card);
                                         }
                                     });
                             });
    }
    return picture;
}
} // namespace

struct ALLoginGallery::Session
{
    struct Category
    {
        Request                     request;
        bool                        loading  = false;
        int                         selected = 0;
        std::vector<ALLogin::Place> places;
    };
    std::array<Category, 3>                 categories;
    int                                     tab = 0;
    Category&                               active() { return categories[tab]; }
    Request                                 stats;
    std::string                             online;
    std::map<int, std::shared_ptr<Picture>> images;
    bool                                    changed = true;
};

ALLoginGallery::ALLoginGallery(LLPanelLogin& login) : mLogin(login), mSession(std::make_shared<Session>())
{
    setName("login_gallery");
    setFollowsAll();
    setBackgroundVisible(false);
    setRect(login.getLocalRect());
    mSmall     = LLFontGL::getFont({ "Login", "Small", 0 });
    mBody      = LLFontGL::getFont({ "Login", "Medium", 0 });
    mBold      = LLFontGL::getFont({ "Login", "Medium", LLFontGL::BOLD });
    mTitle     = LLFontGL::getFont({ "Login", "Large", LLFontGL::BOLD });
    mHeadline  = LLFontGL::getFont({ "Login", "Huge", LLFontGL::BOLD });
    mGlass     = uiImage(rounded(24), 24);
    mField     = uiImage(rounded(9), 9);
    mShade     = shade();
    mPrimary   = uiImage(primaryButton(), 10);
    mChecked   = uiImage(checkbox(true));
    mUnchecked = uiImage(checkbox(false));
    mGlobe     = uiImage(symbol("globe"));
    mPerson    = uiImage(symbol("person"));
    mLock      = uiImage(symbol("lock"));
    mHouse     = uiImage(symbol("house"));
    mArrow     = uiImage(symbol("chevron.down"));

    // Move the existing widgets, never read or copy their values. Preserve
    // their localized labels, dirty flags, selection, and keyboard handlers.
    for (auto name : { "username_combo", "remember_name", "password_edit", "remember_password", "start_location_combo", "server_combo",
                       "connect_btn", "forgot_password_text", "sign_btn" })
    {
        auto* child = login.getChildView(name);
        // The classic controls follow their parent's top edge, including
        // across a window resize while the gallery owns them.
        auto* parent = child->getParent();
        auto  rect   = child->getRect();
        rect.translate(0, -parent->getRect().getHeight());
        mFields.push_back({ child, parent, rect });
        addChild(child);
    }
    styleForm(true);
    int i = 0;
    for (auto key : { "hot", "new", "featured", "events", "status" })
    {
        mTabs[i] = action(*this, key, [this, i] { browse(i); });
        mTabs[i]->setLabel(login.getString(key));
        mTabs[i]->setFont(mBold);
        ++i;
    }
    for (int slot = 0; slot < mCards.size(); ++slot)
    {
        mCards[slot] = action(*this, "destination_" + std::to_string(slot),
                              [this, slot] { select(mSession->active().selected / mColumns * mColumns + slot); });
    }
    mPrevious = action(*this, "previous", [this] { select(mSession->active().selected - 1); });
    mNext     = action(*this, "next", [this] { select(mSession->active().selected + 1); });
    mVisit    = action(*this, "visit", [this] { visit(); });
    mVisit->setLabel(login.getString("visit"));
    mVisit->setFont(mBold);
    arrange();
    const auto now = std::time(nullptr);
    std::tm    local{};
    localtime_r(&now, &local);
    char clock[6]{};
    std::strftime(clock, sizeof(clock), "%H:%M", &local);
    std::string online = login.getString("online");
    LLStringUtil::replaceString(online, "[TIME]", clock);
    mSession->stats.get("https://api.secondlife.com/datafeeds/secondlife.xml",
                        [weak = std::weak_ptr(mSession), format = std::move(online),
                         unavailable = login.getString("offline_count")](const LLSD::Binary& data) mutable
                        {
                            if (auto session = weak.lock())
                            {
                                auto count = inworld(bytes(data));
                                if (count)
                                    LLStringUtil::replaceString(format, "[COUNT]", grouped(*count));
                                session->online = count ? format : unavailable;
                            }
                        });
    browse(0);
}

ALLoginGallery::~ALLoginGallery() = default;

void ALLoginGallery::restoreForm()
{
    styleForm(false);
    for (const auto& field : mFields)
    {
        field.parent->addChild(field.view);
        auto rect = field.rect;
        rect.translate(0, field.parent->getRect().getHeight());
        field.view->setShape(rect);
    }
}

void ALLoginGallery::styleForm(bool active)
{
    auto& colors = LLUIColorTable::instance();
    for (auto name : { "username_combo", "start_location_combo", "password_edit" })
    {
        LLLineEditor* editor = nullptr;
        if (auto* combo = findChild<LLComboBox>(name))
        {
            editor = combo->getChild<LLLineEditor>("Combo Text Entry");
            combo->getChild<LLButton>("Combobox Button")->setImageOverlay(active ? "" : "ComboButton_Arrow");
        }
        else
        {
            editor = getChild<LLLineEditor>(name);
            editor->setBgImage(LLUI::getUIImage(active ? "TextField_Transparent" : "TextField_Off"));
            editor->setBgImageFocused(LLUI::getUIImage(active ? "TextField_Transparent" : "TextField_Active"));
        }
        editor->setFont(active ? mBody : LLFontGL::getFontSansSerifBig());
        editor->setFgColor(active ? LLUIColor(white) : colors.getColor("TextFgColor"));
        editor->setCursorColor(active ? LLUIColor(white) : colors.getColor("TextCursorColor"));
        editor->setTentativeFgColor(
            active ? LLUIColor(secondary) : colors.getColor(editor->getName() == "password_edit" ? "TextFgTentativeColor" : "TextFgColor"));
        S32 left, right;
        editor->getTextPadding(&left, &right);
        editor->setTextPadding(active ? 39 : 8, right);
    }
    for (auto name : { "remember_name", "remember_password" })
    {
        auto* button = getChildView(name)->getChild<LLButton>("CheckboxCtrl Button");
        button->setImageSelected(active ? mChecked : LLUI::getUIImage("Checkbox_Slim_On"));
        button->setImageUnselected(active ? mUnchecked : LLUI::getUIImage("Checkbox_Slim_Off"));
        button->setImagePressed(active ? mUnchecked : LLUI::getUIImage("Checkbox_Slim_Off"));
    }
    auto* grid      = getChild<LLComboBox>("server_combo")->getChild<LLButton>("Drop Down Button");
    auto  gridImage = LLUI::getUIImage(active ? "Transparent" : "TextField_Active");
    grid->setImageUnselected(gridImage);
    grid->setImageSelected(gridImage);
    grid->setImagePressed(gridImage);
    grid->setFont(active ? mBody : LLFontGL::getFontSansSerifBig());
    grid->setLeftHPad(active ? 39 : 10);
    grid->setUnselectedLabelColor(colors.getColor(active ? "White" : "Black"));
    grid->setSelectedLabelColor(colors.getColor(active ? "White" : "Black"));
    grid->setImageOverlay(active ? "" : "ComboButton_Arrow");

    auto* connect = getChild<LLButton>("connect_btn");
    auto* sign    = getChild<LLButton>("sign_btn");
    for (auto* button : { connect, sign })
    {
        std::string base = button == connect ? "PushButton_Login" : "PushButton_Sign";
        button->setFont(active ? mBold : LLFontGL::getFont({ "SansSerif", button == connect ? "Large" : "Medium", LLFontGL::BOLD }));
        button->setImageUnselected(LLUI::getUIImage(active ? "Transparent" : base));
        button->setImagePressed(LLUI::getUIImage(active ? "Transparent" : base + "_Pressed"));
        button->setImageHoverUnselected(LLUI::getUIImage(active ? "Transparent" : base + "_Over"));
        button->setImageDisabled(LLUI::getUIImage(active ? "Transparent" : "PushButton_Disabled"));
    }
    connect->setUnselectedLabelColor(colors.getColor(active ? "White" : "Black"));
    connect->setDisabledLabelColor(colors.getColor(active ? "White" : "Black"));
}

void ALLoginGallery::browse(int tab)
{
    if (tab >= 3)
    {
        LLWeb::loadURLExternal(tab == 3 ? "https://secondlife.com/my/community/events/index.php" : "https://status.secondlifegrid.net/");
        return;
    }
    if (mSession->tab != tab)
        mSession->images.clear();
    mSession->tab = tab;
    auto& page    = mSession->active();
    if (page.places.empty() && !page.loading)
    {
        page.loading                  = true;
        constexpr const char* paths[] = { "busiest/?maturity=gm&limit=25&min_pop=20&max_pop=1000", "?category=new&maturity=gm&limit=25",
                                          "?category=editor&maturity=gm&limit=25" };
        page.request.get(std::string("https://viewer-splash-v2.secondlife.com/api/v1/destinations/") + paths[tab],
                         [weak = std::weak_ptr(mSession), tab](const LLSD::Binary& data)
                         {
                             if (auto session = weak.lock())
                             {
                                 auto& category   = session->categories[tab];
                                 category.places  = destinations(bytes(data));
                                 category.loading = false;
                                 session->changed = true;
                             }
                         });
    }
    updateCards();
}

void ALLoginGallery::select(int index)
{
    auto& page = mSession->active();
    int   size = int(page.places.size());
    if (size == 0)
        return;
    page.selected = (index + size) % size;
    updateCards();
}

void ALLoginGallery::visit()
{
    const auto& page = mSession->active();
    if (page.places.empty() || !LLGridManager::instance().isInProductionGrid() || LLStartUp::getStartupState() >= STATE_LOGIN_CLEANUP)
        return;
    const auto& place = page.places[page.selected];
    LLPanelLogin::autologinToLocation(LLSLURL(place.region, LLVector3(place.x, place.y, place.z)));
}

void ALLoginGallery::updateCards()
{
    const auto& page  = mSession->active();
    const int   first = page.selected / mColumns * mColumns;
    std::erase_if(mSession->images, [&](const auto& entry) { return entry.first < first || entry.first >= first + mColumns; });
    for (int i = 0; i < mCards.size(); ++i)
    {
        int  index   = first + i;
        bool visible = i < mColumns && index < page.places.size();
        mCards[i]->setVisible(visible);
        if (!visible)
            continue;
        const auto& place = page.places[index];
        mCards[i]->setToolTip(place.name + "\n" + place.description);
        if (!mSession->images.contains(index))
            mSession->images[index] = loadPicture(place.image);
    }
    mPrevious->setVisible(page.places.size() > 1);
    mNext->setVisible(page.places.size() > 1);
    mVisit->setVisible(!page.places.empty());
    mSession->changed = false;
}

void ALLoginGallery::reshape(S32 width, S32 height, bool called_from_parent)
{
    LLPanel::reshape(width, height, called_from_parent);
    if (mVisit)
        arrange();
}

void ALLoginGallery::arrange()
{
    int  w = getRect().getWidth(), h = getRect().getHeight();
    bool grid         = getChildView("server_combo")->getVisible();
    auto layout       = ALLogin::layout(w, h, grid);
    mMargin           = layout.margin;
    mColumns          = layout.columns;
    mWidth            = layout.guideWidth;
    mCardHeight       = layout.cardHeight;
    int body          = layout.formWidth;
    int height        = layout.formHeight;
    mForm             = box(w - mMargin - body, (h - height) / 2, body, height);
    int       pad     = body / 12;
    int       left    = mForm.mLeft + pad;
    int       content = body - 2 * pad;
    const int field   = layout.fieldHeight;
    auto      place   = [&](const char* name, int y, int size)
    {
        getChildView(name)->setShape(box(left, mForm.mBottom + y, content, size));
    };
    place("sign_btn", layout.sign, field);
    place("forgot_password_text", (layout.sign + field + layout.connect - 18) / 2, 18);
    place("connect_btn", layout.connect, field + 3);
    if (grid)
        place("server_combo", layout.server, field);
    place("start_location_combo", layout.location, field);
    place("password_edit", layout.password, field);
    place("remember_password", layout.password - 26, 24);
    place("username_combo", layout.username, field);
    place("remember_name", layout.username - 26, 24);

    int tabWidth = std::min(108, mWidth / 5);
    for (int i = 0; i < mTabs.size(); ++i)
        mTabs[i]->setShape(box(mMargin + i * tabWidth, h - mMargin - 38, tabWidth, 38));
    int cardWidth = (mWidth - 68 - (mColumns - 1) * 12) / mColumns;
    for (int i = 0; i < mColumns; ++i)
        mCards[i]->setShape(box(mMargin + 34 + i * (cardWidth + 12), mMargin, cardWidth, mCardHeight));
    mPrevious->setShape(box(mMargin - 4, mMargin + mCardHeight / 2 - 22, 32, 44));
    mNext->setShape(box(mMargin + mWidth - 28, mMargin + mCardHeight / 2 - 22, 32, 44));
    mVisit->setShape(box(mMargin, mMargin + mCardHeight + std::min(38, h / 30), 192, 42));
    updateCards();
}

void ALLoginGallery::draw()
{
    if (mSession->changed)
        updateCards();
    auto       found = mSession->images.find(mSession->active().selected);
    const auto rect  = getLocalRect();
    gl_rect_2d(rect, LLColor4(.09f, .16f, .26f, 1.f));
    if (found != mSession->images.end() && found->second->full && rect.getHeight() > 0)
    {
        const auto& image = found->second->full;
        F32         scale = std::max(F32(rect.getWidth()) / image->getWidth(), F32(rect.getHeight()) / image->getHeight());
        int         w = ll_round(image->getWidth() * scale), h = ll_round(image->getHeight() * scale);
        image->draw((rect.getWidth() - w) / 2, (rect.getHeight() - h) / 2, w, h);
    }
    mShade->draw(rect);
    drawGuide();
    drawForm();
    LLPanel::draw();
}

void ALLoginGallery::drawGuide()
{
    const auto& tab = mTabs[mSession->tab]->getRect();
    gl_rect_2d(tab.mLeft + 8, tab.mBottom, tab.mRight - 8, tab.mBottom - 2, white);
    drawLabel(mBody, mSession->online, mMargin + 9, tab.mBottom - 26, mWidth - 10, secondary);
    const auto& page  = mSession->active();
    auto        visit = mVisit->getRect();
    if (page.places.empty())
    {
        drawLabel(mBody, mLogin.getString(page.loading ? "loading" : "no_results"), mMargin, visit.mTop, mWidth);
        return;
    }
    const auto& place      = page.places[page.selected];
    auto        population = [&](const Place& entry)
    {
        if (!entry.population)
            return mLogin.getString("unknown_count");
        auto text = mLogin.getString(*entry.population == 1 ? "one_person" : "people");
        LLStringUtil::replaceString(text, "[COUNT]", grouped(*entry.population));
        return text;
    };
    const int   base    = visit.mTop;
    const bool  compact = getRect().getHeight() < 680 || mWidth < 560;
    const auto* heading = compact ? mTitle : mHeadline;
    drawLabel(heading, place.name, mMargin, base + (compact ? 66 : 104), mWidth);
    drawLabel(mBold, population(place), mMargin, base + (compact ? 31 : 62), mWidth, secondary);
    if (!compact)
        drawLabel(mBody, place.description, mMargin, base + 29, mWidth);
    drawPrimary(mVisit);
    if (mNext->getVisible())
    {
        for (auto* button : { mPrevious, mNext })
        {
            auto r = button->getRect();
            drawLabel(mTitle, button == mPrevious ? "‹" : "›", r.getCenterX(), r.getCenterY(), r.getWidth(), white, LLFontGL::HCENTER);
        }
    }
    for (int i = 0; i < mColumns && mCards[i]->getVisible(); ++i)
    {
        int         index  = page.selected / mColumns * mColumns + i;
        const auto& item   = page.places[index];
        auto        rect   = mCards[i]->getRect();
        auto        border = rect;
        border.stretch(index == page.selected ? 2 : 1);
        mField->draw(border, index == page.selected ? white : white % .36f);
        mField->draw(rect, LLColor4(.05f, .09f, .15f, 1.f));
        auto& picture = mSession->images.at(index);
        if (picture->card)
            picture->card->draw(rect);
        int x = rect.mLeft + 10, y = rect.mBottom, width = rect.getWidth() - 20;
        drawLabel(mSmall, item.name, x, y + 32, width);
        drawLabel(mSmall, population(item), x, y + 13, width, secondary);
    }
}

void ALLoginGallery::drawPrimary(LLButton* button)
{
    auto edge = button->getRect();
    edge.stretch(1);
    const F32 alpha = button->getEnabled() ? 1.f : .53f;
    mField->draw(edge, LLColor4(.42f, .76f, 1.f, .62f * alpha));
    auto tint = button->hasMouseCapture() ? LLColor4(.70f, .80f, .92f, 1.f) : white;
    mPrimary->draw(button->getRect(), tint % alpha);
}

void ALLoginGallery::drawForm()
{
    auto edge = mForm;
    edge.stretch(1);
    mGlass->draw(edge, white % .33f);
    mGlass->draw(mForm, LLColor4(.035f, .055f, .11f, .88f));
    const auto& user   = getChildView("username_combo")->getRect();
    int         center = mForm.getCenterX();
    int         gap    = mForm.mTop - user.mTop;
    int         logo   = std::clamp(gap - 76, 24, 84);
    int         titleY = user.mTop + std::min(44, gap / 4);
    if (gap >= 92)
    {
        LLUI::getUIImage("ReziumViewer128")->draw(center - logo / 2, titleY + 25, logo, logo);
    }
    drawLabel(mTitle, "Rezium Viewer", center, titleY, mForm.getWidth() - 14, white, LLFontGL::HCENTER);
    auto field = [&](const char* name, LLUIImagePtr icon, bool dropdown)
    {
        auto*      control = getChild<LLUICtrl>(name);
        const auto rect    = control->getRect();
        auto       border  = rect;
        border.stretch(control->hasFocus() ? 2 : 1);
        mField->draw(border, control->hasFocus() ? LLColor4(.2f, .65f, 1.f, 1.f) : white % .34f);
        mField->draw(rect, LLColor4(.13f, .16f, .22f, .92f));
        if (icon)
            icon->draw(rect.mLeft + 10, rect.getCenterY() - 10, 20, 20);
        if (dropdown && mArrow)
            mArrow->draw(rect.mRight - 23, rect.getCenterY() - 7, 14, 14);
    };
    field("username_combo", mPerson, true);
    field("password_edit", mLock, false);
    field("start_location_combo", mHouse, true);
    if (getChildView("server_combo")->getVisible())
        field("server_combo", mGlobe, true);
    auto loc = getChildView("start_location_combo")->getRect();
    drawLabel(mSmall, mLogin.getChild<LLTextBox>("location_text")->getText(), loc.mLeft, loc.mTop + 14, loc.getWidth());
    drawPrimary(getChild<LLButton>("connect_btn"));
    auto* sign     = getChild<LLButton>("sign_btn");
    auto  signEdge = sign->getRect();
    signEdge.stretch(1);
    mField->draw(signEdge, white % .36f);
    mField->draw(sign->getRect(), LLColor4(.11f, .13f, .18f, sign->hasMouseCapture() ? .54f : .89f));
}
