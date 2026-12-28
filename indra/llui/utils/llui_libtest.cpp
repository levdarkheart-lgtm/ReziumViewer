/**
 * @file llui_libtest.cpp
 * @brief Integration test for the LLUI library
 *
 * $LicenseInfo:firstyear=2009&license=viewerlgpl$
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

#include "llui_libtest.h"

// project includes
#include "alparamfingerprint.h"
#include "alstudio.h"
#include "almenulabel.h"
#include "alsigninlayout.h"
#include "alportrait.h"
#include "alrecentportraits.h"
#include "alretinaicon.h"
#include "lllayoutstack.h"
#include "llsearcheditor.h"
#include "alxuischema.h"
#include "llwidgetreg.h"

// linden library includes
#include "llcontrol.h"      // LLControlGroup
#include "lldir.h"
#include "lldiriterator.h"
#include "llerrorcontrol.h"
#include "llbutton.h"
#include "llfloater.h"
#include "llfontfreetype.h"
#include "llfontgl.h"
#include "llfontregistry.h"
#include "lltexture.h"
#include "lltransutil.h"
#include "lltrans.h"
#include "llui.h"
#include "lluictrlfactory.h"

#include <pugixml.hpp>

#include <filesystem>
#include <iostream>
#include <map>

// *TODO: make this a test
// *TODO: teach Parabuild about this program, run automatically after full builds

// I believe these must be globals, not stack variables.  JC
LLControlGroup gSavedSettings("Global");    // saved at end of session
LLControlGroup gSavedPerAccountSettings("PerAccount"); // saved at end of session
LLControlGroup gWarningSettings("Warnings"); // persists ignored dialogs/warnings

// [RLVa:KB] - Checked: 2010-11-12 (RLVa-1.2.2a) | Added: RLVa-1.2.2a
#include "llavatarname.h"

// Stub for rlvGetAnonym
const std::string& rlvGetAnonym(const LLAvatarName& avName)
{
    static std::string strAnonym = "A resident";
    return strAnonym;
}
// [/RLVa:KB]

// LLUIImage's constructor caches getWidth()/getHeight(), and those dereference
// the texture. Virtual dispatch is not yet active during that base-class
// construction, so a subclass override cannot stand in for it -- the old
// "NULL ImageGL, don't deref!" arrangement now crashes. Supply a real texture.
class TestTexture : public LLTexture
{
public:
    S32 getWidth(S32 discard_level = -1) const override { return 16; }
    S32 getHeight(S32 discard_level = -1) const override { return 16; }
};

// We can't create LLImageGL objects because we have no window or rendering
// context.  Provide enough of an LLUIImage to test the LLUI library without
// an underlying image.
class TestUIImage : public LLUIImage
{
public:
    TestUIImage()
    :   LLUIImage( std::string(), new TestTexture() )
    { }

    /*virtual*/ S32 getWidth() const
    {
        return 16;
    }

    /*virtual*/ S32 getHeight() const
    {
        return 16;
    }
};


// We need to supply dummy images
class TestImageProvider : public LLImageProviderInterface
{
public:
    LLPointer<LLUIImage> getUIImage(std::string_view name, S32 priority) override
    {
        return makeImage();
    }

    LLPointer<LLUIImage> getUIImageByID(const LLUUID& id, S32 priority) override
    {
        return makeImage();
    }

    void cleanUp() override
    {
    }

    LLPointer<LLUIImage> makeImage()
    {
        LLPointer<LLUIImage> image = new TestUIImage();
        mImageList.push_back(image);
        return image;
    }

public:
    // Unclear if we need this, hold on to one copy of each image we make
    std::vector<LLPointer<LLUIImage> > mImageList;
};
TestImageProvider gTestImageProvider;

void init_llui(const std::string& skin)
{
    // Font lookup needs directory support
    const char* newview_path = LLUI_LIBTEST_APP_RO_DIR;
    gDirUtilp->initAppDirs("SecondLife", newview_path);
    gDirUtilp->setSkinFolder(skin, "en");

    // colors are no longer stored in a LLControlGroup file
    LLUIColorTable::instance().loadFromSettings();

    std::string config_filename = gDirUtilp->getExpandedFilename(LL_PATH_APP_SETTINGS, "settings.xml");
    // This is the default settings file, so load it as defaults the way
    // LLAppViewer does. Loading it as user settings marks every control
    // PERSIST_ALWAYS, and the first one declared without a comment is fatal.
    gSavedSettings.loadFromFile(config_filename, true);

    // See LLAppViewer::init()
    LLUI::settings_map_t settings;
    settings["config"] = &gSavedSettings;
    settings["ignores"] = &gWarningSettings;
    settings["floater"] = &gSavedSettings;
    settings["account"] = &gSavedPerAccountSettings;

    // Don't use real images as we don't have a GL context. LLUI's constructor
    // stands up LLRender2D with the same provider, and there is no audio here.
    // Buttons and window collapse call the audio hook directly.
    const LLUIAudioCallback silent = [](const LLUUID&) {};
    LLUI::createInstance(settings, &gTestImageProvider, silent, silent);

    // Each widget's own static registrar already runs, so registering here as
    // well trips the duplicate-key check. This is only needed where the
    // linker has dropped those translation units.
    const bool register_widgets = false;
    LLWidgetReg::initClass( register_widgets );

    // Otherwise we get translation warnings when setting up floaters
    // (tooltips for buttons)
    std::set<std::string> default_args;
    LLTransUtil::parseStrings("strings.xml", default_args);
    LLTransUtil::parseLanguageStrings("language_settings.xml");
    LLFontManager::initClass();

    // Creating widgets apparently requires fonts to be initialized,
    // otherwise it crashes.
    LLFontGL::initClass(96.f, 1.f, 1.f,
                        gDirUtilp->getAppRODataDir(),
                        ALViewerTheme::fontOverrides(LLSD()),
                        false );    // don't create gl textures

    LLFloaterView::Params fvparams;
    fvparams.name("Floater View");
    fvparams.rect( LLRect(0,480,640,0) );
    fvparams.mouse_opaque(false);
    fvparams.follows.flags(FOLLOWS_ALL);
    fvparams.tab_stop(false);
    gFloaterView = LLUICtrlFactory::create<LLFloaterView> (fvparams);
}

// Every attribute of every element of every XUI file under a directory,
// asked of the schema. A tag llui does not register is skipped -- most of
// the viewer's own widgets are, and a parameter element is not a tag at all
// -- so this says what the model gets wrong about the widgets it does know,
// which is the question a schema has to answer before anything relies on it.
namespace
{
    void checkAttributes(const std::string& root)
    {
        const ALXUISchema& schema = ALXUISchema::get();
        std::map<std::string, size_t> unknown;
        size_t files = 0;
        size_t checked = 0;
        size_t elements = 0;

        std::error_code code;
        for (std::filesystem::recursive_directory_iterator it(root, code), end;
             it != end; it.increment(code))
        {
            if (code || !it->is_regular_file() || it->path().extension() != ".xml")
            {
                continue;
            }

            pugi::xml_document document;
            if (!document.load_file(it->path().c_str()))
            {
                continue;
            }
            ++files;

            std::vector<pugi::xml_node> stack{ document.document_element() };
            while (!stack.empty())
            {
                const pugi::xml_node node = stack.back();
                stack.pop_back();
                for (pugi::xml_node child : node.children())
                {
                    if (child.type() == pugi::node_element)
                    {
                        stack.push_back(child);
                    }
                }

                ++elements;
                const ALXUISchema::Tag* tag = schema.tag(node.name());
                if (!tag)
                {
                    continue;
                }
                for (const pugi::xml_attribute attribute : node.attributes())
                {
                    ++checked;
                    if (!schema.accepts(tag->name, attribute.name()))
                    {
                        ++unknown[std::string(node.name()) + " " + attribute.name()];
                    }
                }
            }
        }

        std::cout << "XUI attributes under " << root << "\n"
                  << "  files            : " << files << "\n"
                  << "  elements         : " << elements << "\n"
                  << "  attributes asked : " << checked << "\n"
                  << "  names unanswered : " << unknown.size() << "\n";
        for (const auto& entry : unknown)
        {
            std::cout << "    " << entry.first << " : " << entry.second << "\n";
        }
    }
}

// Keep the real Build Tools frame and toolbar together. A root-only
// floater check cannot see tools laid out beneath the window controls.
static bool checkBuildToolsHeader(bool studio)
{
    const std::string file = "floater_tools.xml";
    LLXMLNodePtr root;
    if (!LLUICtrlFactory::getLayeredXMLNode(file, root)) return false;
    // The remaining object editors depend on the viewer and an active selection.
    bool past_status = false;
    for (auto node = root->getFirstChild(); node; )
    {
        auto next = node->getNextSibling();
        std::string name;
        node->getAttributeString("name", name);
        if (past_status) root->deleteChild(node);
        else past_status = name == "text status";
        node = next;
    }
    if (!past_status) return false;

    std::string selected;
    LLFloater tools{LLSD()};
    tools.getCommitCallbackRegistrar().add("BuildTool.setTool",
        [&](LLUICtrl*, const LLSD& tool) { selected = tool.asString(); });
    if (!tools.buildFromXML(root, file)) return false;
    const auto* status = tools.findChildView("text status");
    if (!status) return false;
    const auto check = [&]() {
        S32 right = 0;
        for (const char* action : {"Focus", "Move", "Edit", "Create", "Land"})
        {
            std::string name(action);
            LLStringUtil::toLower(name);
            auto* tool = tools.findChild<LLButton>("button " + name);
            if (!tool || !tool->getVisible() || !tool->getEnabled()) return false;
            const auto& rect = tool->getRect();
            const auto inset = tools.getRect().getHeight() - rect.mTop;
            LLRect pixels;
            LLUI::instance().screenRectToGL(rect, &pixels);
            if (!tools.getLocalRect().contains(rect) || rect.mLeft <= right ||
                rect.mBottom <= status->getRect().mTop) return false;
            for (const auto* control : {"llfloater_close_btn", "llfloater_minimize_btn", "llfloater_collapse_btn"})
            {
                auto* button = tools.findChildView(control);
                if (!button || !button->getVisible()) return false;
                LLRect frame;
                LLUI::instance().screenRectToGL(button->getRect(), &frame);
                if (pixels.overlaps(frame))
                {
                    std::cerr << action << " overlaps " << control << " at " << inset << " points from top\n";
                    return false;
                }
            }
            if (studio ? inset < tools.getHeaderHeight() + 4 : inset != 11) return false;
            right = rect.mRight;
            tool->onCommit();
            if (selected != action) return false;
        }
        return tools.getCurrentTitle() == (studio ? "Build Tools" : "");
    };
    if (!check()) return false;
    const auto height = tools.getRect().getHeight();
    tools.setCollapsed(true);
    if (!tools.isMinimized() || tools.getCurrentTitle() != "BUILD TOOLS") return false;
    tools.setCollapsed(false);
    return !tools.isMinimized() && tools.getRect().getHeight() == height && check();
}

static int checkAppearance(const std::string& theme)
{
    const bool studio = ALViewerTheme::isStudio(theme);
    const auto layout = studio ? ALViewerTheme::graphite : ALViewerTheme::classic;
    const auto& base = gDirUtilp->getSkinBaseDir();
    bool success = true;
    const auto expect = [&](bool ok, const std::string& item)
    {
        if (!ok) std::cerr << theme << " failed " << item << '\n';
        success &= ok;
    };
    expect(LLTrans::getString("LoginPrecaching") ==
           (studio ? "Preparing your world…" : "Loading world..."), "theme-specific loading text");
    expect(LLTrans::getString("Quit") == "Quit", "inherited sign-in actions");
    expect(studio == ALViewerTheme::active(), "active skin");
    expect(ALViewerTheme::selection(studio, theme == ALViewerTheme::midnight) == theme, "picker");
    for (const char* path : {"widgets/floater.xml", "widgets/button.xml", "panel_chat_header.xml",
                             "panel_progress.xml", "floater_al_progress_view.xml"})
    {
        expect(gDirUtilp->findSkinnedFilename(LLDir::XUI, path) ==
               gDirUtilp->add(base, layout, "xui", "en", path), path);
    }
    if (studio)
    {
        const auto& colors = LLUIColorTable::instance();
        const auto accent = colors.getColor("StudioAccent").get();
        expect((accent.mV[VBLUE] > accent.mV[VGREEN]) == (theme == ALViewerTheme::midnight), "palette");
        expect(colors.getColor("EmphasisColor").get() == accent, "inherited accent");
        expect(colors.getColor("LoginTagline").get() == accent, "login accent");
        expect(colors.getColor("LoginActionLabel").get() == colors.getColor("StudioOnAccent").get(),
               "login button contrast");
        expect(colors.getColor("PreferenceResponseBackground").get() == colors.getColor("StudioInput").get(),
               "response editor background");
        expect(gDirUtilp->findSkinnedFilename(LLDir::TEXTURES, "chrome/window.png") ==
               gDirUtilp->add(base, theme, "textures", "chrome/window.png"), "palette surface");
        expect(gDirUtilp->findSkinnedFilename(LLDir::TEXTURES, "chrome/bearing.png") ==
               gDirUtilp->add(base, layout, "textures", "chrome/bearing.png"), "shared bearing");
    }

    LLSD custom;
    custom["SansSerifBase"] = "Inter";
    expect(ALViewerTheme::fontOverrides(custom)["SansSerifBase"].asString() == "Inter", "explicit face");
    const auto& params = LLUICtrlFactory::getDefaultParams<LLFloater>();
    const LLFontGL* title = params.header_font;
    expect(title && title->getLineHeight() <= params.header_height(), "title height");
    if (title)
    {
        const auto info = title->getFontDesc().normalize();
        std::cout << theme << " window title " << info.getName() << ' ' << info.getSize()
                  << " style " << int(info.getStyle()) << " padding " << params.header_vpad() << '\n';
        expect(info.getName() == "SansSerif" && info.getSize() == (studio ? "Medium" : "Small") &&
               info.getStyle() == (studio ? LLFontGL::BOLD : 0), "window title");
        expect(params.header_vpad() == (studio ? 4 : 5), "title padding");
    }
    for (auto* face : {LLFontGL::getFontSansSerif(), LLFontGL::getFontSansSerifBold()})
    {
        const std::string name = face && face->getFontFreetype() ? face->getFontFreetype()->getName() : "";
        std::cout << theme << " UI face " << name << '\n';
        expect(!name.empty() && name.ends_with("SFNS.ttf") == studio, "system font selection");
    }
    // Load through the real filename reference. Building panel_progress.xml
    // directly skips the parent layout pass that positions its children.
    struct MainPanel : LLPanel { MainPanel() : LLPanel() {} };
    // The viewer also loads the collapse control from settings_alchemy.xml.
    gSavedSettings.declareBOOL("ShowFloaterCollapseButton", true, "Include collapse in the frame test");
    LLFloater::initClass();
    const auto original_scale = LLUI::getScaleFactor();
    for (const F32 scale : {1.f, 1.5f, 2.f, 2.5f})
    {
        LLUI::setScaleFactor(LLVector2(scale, scale));
        expect(checkBuildToolsHeader(studio), "Build Tools header and toolbar at " + std::to_string(scale));
    }
    LLUI::setScaleFactor(original_scale);
    MainPanel root;
    if (!root.buildFromFile("main_view.xml")) return 1;
    auto* progress = root.findChildView("progress_view");
    if (!progress) return 1;
    progress->setVisible(true);
    auto* card = progress->findChildView("panel4");
    if (!card) return 1;
    auto layout_card = studio ? std::make_unique<ALSignInLayout>(*card) : nullptr;
    for (auto size : {LLCoordGL(1024, 768), LLCoordGL(1728, 1084), LLCoordGL(800, 600),
                      LLCoordGL(3440, 1440), LLCoordGL(400, 440), LLCoordGL(320, 440), LLCoordGL(1024, 768)})
    {
        if (!studio && size.mX < 800) continue;
        root.reshape(size.mX, size.mY);
        if (studio)
        {
            card->getChild<LLTextBox>("progress_text")->setValue("Requesting region capabilities…");
            card->getChild<LLTextBox>("message_text")->setValue("Welcome back");
            layout_card->arrange(size.mX, size.mY);
        }
        // Classic centers its progress panel with nested stacks. Mirror
        // the frame layout pass before inspecting child screen positions.
        LLLayoutStack::updateClass();
        const LLRect bounds = progress->calcScreenRect();
        const auto checkControl = [&](const char* name)
        {
            auto* control = progress->findChildView(name);
            expect(control && control->isInVisibleChain() &&
                   control->getRect().notEmpty() && bounds.contains(control->calcScreenRect()),
                   std::string("embedded sign-in ") + name);
        };
        for (auto name : {"title_text", "login_progress_bar", "progress_text", "message_text", "cancel_btn"})
            checkControl(name);
        if (studio)
        {
            checkControl("brand");
            checkControl("login_percent");
            const auto rect = [card](const char* name) { return card->getChildView(name)->calcScreenRect(); };
            auto* status = card->getChild<LLTextBox>("progress_text");
            auto* message = card->getChild<LLTextBox>("message_text");
            const auto verify = [&]()
            {
                const auto group = card->calcScreenRect();
                expect(bounds.contains(group) && std::abs(bounds.getCenterX() - group.getCenterX()) <= 1,
                       "centered sign-in controls");
                for (auto name : {"brand", "title_text", "progress_text", "login_progress_bar", "login_percent", "cancel_btn"})
                    expect(group.contains(rect(name)), std::string("inside sign-in panel ") + name);
                expect(group.mTop < bounds.mBottom + bounds.getHeight() / 2 || size.mX < 800,
                       "caption stays below the destination");
                expect(rect("title_text").getWidth() >= 224, "localized heading width");
                expect(rect("brand").mRight < rect("title_text").mLeft &&
                       rect("title_text").mLeft == rect("progress_text").mLeft &&
                       rect("title_text").mBottom > rect("progress_text").mTop, "aligned sign-in heading");
                expect(rect("meter").mRight < rect("cancel_btn").mLeft &&
                       rect("meter").getCenterY() == rect("cancel_btn").getCenterY(),
                       "Quit shares the progress baseline");
                expect(rect("meter").mLeft == (group.getWidth() < 560 ?
                       group.mLeft : rect("progress_text").mLeft), "adaptive meter");
                expect(rect("login_progress_bar").getCenterY() == rect("login_percent").getCenterY() &&
                       rect("login_progress_bar").mRight < rect("login_percent").mLeft, "aligned percentage");
                expect(rect("progress_text").mBottom > rect("meter").mTop &&
                       rect("progress_text").getHeight() >= status->getTextPixelHeight(), "wrapped status");
                if (!message->getText().empty())
                {
                    expect(group.contains(rect("message_text")) && rect("message_text").mTop < rect("meter").mBottom &&
                           rect("message_text").getHeight() >= message->getTextPixelHeight(), "wrapped announcement");
                }
            };
            verify();
            const auto original = card->getRect();
            const auto label = status->getRect();
            const auto baseline = rect("meter").getCenterY();
            status->setValue("The world is taking longer than expected. You can wait, or quit and try again.");
            message->setValue("Announcement with multiple lines of text that need to wrap in a narrow window.\nSecond line.\nThird line.");
            layout_card->arrange(size.mX, size.mY);
            verify();
            expect(card->getRect().getHeight() > original.getHeight(), "sign-in grows with text");
            message->setValue("");
            layout_card->arrange(size.mX, size.mY);
            verify();
            expect(!message->isInVisibleChain(), "empty announcement collapses");
            status->setValue("Requesting region capabilities…");
            layout_card->arrange(size.mX, size.mY);
            expect(rect("meter").getCenterY() == baseline, "announcement preserves baseline");
            message->setValue("Welcome back");
            layout_card->arrange(size.mX, size.mY);
            expect(card->getRect() == original && status->getRect() == label, "sign-in restores without drift");
        }
    }
    if (studio)
    {
        MainPanel header;
        if (!header.buildFromFile("panel_status_bar.xml")) return 1;
        auto* field = header.findChild<LLSearchEditor>("search_menu_edit");
        if (!field) return 1;
        for (const S32 width : {164, 110})
        {
            field->reshape(width, 22);
            field->layoutMenuSearch();
            const auto glass = field->getChild<LLButton>("search button")->getRect();
            const auto clear = field->getChild<LLButton>("clear button")->getRect();
            S32 left = 0, right = 0;
            field->getChild<LLLineEditor>("filter edit box")->getTextPadding(&left, &right);
            expect(glass.getCenterY() == 11 && clear.getCenterY() == 11 &&
                   glass.mLeft == width - clear.mRight && left >= glass.mRight + 4 &&
                   width - right <= clear.mLeft - 4, "menu search alignment");
        }
        MainPanel toast;
        if (!toast.buildFromFile("panel_stream_info_toast.xml")) return 1;
        auto* badge = toast.findChildView("music_icon");
        auto* station = toast.findChildView("message");
        auto* detail = toast.findChildView("stream_details");
        if (!badge || !station || !detail) return 1;
        for (auto width : {264, 312, 200})
        {
            toast.reshape(width, toast.getRect().getHeight());
            const auto icon = badge->getRect();
            const auto title = station->getRect();
            const auto info = detail->getRect();
            expect(icon.getWidth() == icon.getHeight() && icon.mLeft == 12 &&
                   icon.getCenterY() == toast.getLocalRect().getCenterY(), "stream badge alignment");
            expect(title.mLeft == info.mLeft && title.mLeft == icon.mRight + 12 &&
                   title.mRight == width - 12 && info.mRight == title.mRight &&
                   title.mBottom >= info.mTop && title.mTop == icon.mTop &&
                   std::abs(info.mBottom - icon.mBottom) <= 1, "stream text alignment");
        }
    }
    // A clipped local image uses its source pixels for sampling but
    // reports the logical icon dimensions to overlay and layout code.
    ALRetinaIcon glyph(std::string("test"), new TestTexture);
    glyph.setClipRegion(LLRectf(0.f, .75f, 1.f, 0.f));
    expect(glyph.getWidth() == 8 && glyph.getHeight() == 6 &&
           glyph.getImage()->getWidth(0) == 16 && glyph.getImage()->getHeight(0) == 16, "Retina icon size");
    expect(ALRetinaIcon::matches("file:///skins/studio/textures/chrome/face@2x.png") &&
           !ALRetinaIcon::matches("file:///skins/studio/textures/chrome/face.png") &&
           !ALRetinaIcon::matches("file:///icons/face@2x.png") &&
           !ALRetinaIcon::matches("https://example.invalid/textures/chrome/face@2x.png"), "Retina icon scope");
    expect(ALPortrait::pixels(32, 1.f) == 32 && ALPortrait::pixels(30, 2.f) == 60 &&
           ALPortrait::pixels(32, 2.f) == 64 && ALPortrait::pixels(40, 2.f) == 80 &&
           ALPortrait::pixels(64, 3.f) == 128, "portrait backing pixel budget");
    ALPortrait::Recent recent;
    const auto first = LLUUID::generateNewID();
    const auto second = LLUUID::generateNewID();
    expect(!recent.keep(first, 80, 80, 31.f, false), "unrequested photo");
    recent.requested(first);
    recent.requested(second);
    for (size_t i = 2; i < ALPortrait::Recent::capacity; ++i)
    {
        recent.requested(LLUUID::generateNewID());
    }
    recent.requested(first);
    recent.requested(LLUUID::null);
    expect(recent.keep(second, 80, 80, 31.f, false), "repeat and null use no extra slot");
    recent.requested(LLUUID::generateNewID());
    expect(recent.keep(first, 128, 128, 599.f, false) &&
           !recent.keep(second, 80, 80, 31.f, false), "least recently requested photo evicted");
    expect(!recent.keep(first, 80, 80, 600.f, false) &&
           !recent.keep(first, 80, 80, 31.f, true) &&
           !recent.keep(first, 0, 80, 31.f, false) &&
           !recent.keep(first, 80, 129, 31.f, false), "idle, pressure and size limits");
    recent.clear();
    expect(!recent.keep(first, 80, 80, 31.f, false), "portrait cache shutdown");
    // All wedges face the same way, the core covers a disc, and the
    // antialias fringe ends in transparent vertices at unit radius.
    const auto& mesh = ALPortrait::triangles();
    float area = 0.f;
    for (size_t i = 0; i < mesh.size(); i += 3)
    {
        const auto xy = [](const ALPortrait::Point& v)
        {
            const float scale = v.outer ? 1.f : .95f;
            return LLVector2(v.x * scale, v.y * scale);
        };
        auto a = xy(mesh[i]), b = xy(mesh[i + 1]), c = xy(mesh[i + 2]);
        float twice = (b.mV[0] - a.mV[0]) * (c.mV[1] - a.mV[1]) -
                      (b.mV[1] - a.mV[1]) * (c.mV[0] - a.mV[0]);
        expect(twice > 0.f, "portrait triangles");
        area += .5f * twice;
    }
    expect(area > 3.11f && area < 3.15f, "portrait coverage");
    // A long bilingual title and a dynamic name must never be case-folded.
    expect(ALViewerTheme::heading("PREFERENCES") == "Preferences" &&
           ALViewerTheme::heading("[NAME]") == "[NAME]" &&
           ALViewerTheme::heading("ABC 日本語") == "ABC 日本語", "English title casing");
    if (studio)
    {
        expect(gDirUtilp->findSkinnedFilename(LLDir::TEXTURES, "chrome/sender.png") ==
               gDirUtilp->add(base, theme, "textures", "chrome/sender.png"), "sender badge");
        // Exercise the same cached label across scale changes. Compare a
        // different flat capital from the one used to measure the font.
        ALMenuLabelMetrics menu;
        for (const F32 scale : {1.f, 1.5f, 2.f, 2.5f, 1.f})
        {
            LLFontGL::initClass(96.f, scale, scale, gDirUtilp->getAppRODataDir(),
                                ALViewerTheme::fontOverrides(LLSD()), false);
            const auto* font = LLFontGL::getFontSansSerif();
            const S32 bottom = ll_round(menu.baseline(*font, 30) * scale);
            const auto* cap = font->getFontFreetype()->getGlyphInfo('M', EFontGlyphType::Unspecified);
            expect(cap && std::abs(ll_round(30.f * scale) - cap->mYBearing - 2 * bottom) <= 1,
                   "world menu cap margins");
        }
    }
    return success ? 0 : 1;
}

int main(int argc, char** argv)
{
    // Must init LLError for llerrs to actually cause errors.
    LLError::initForApplication(".", ".");
    // Loading settings logs a line per unrecognized variable, which buries
    // anything this program actually prints.
    LLError::setDefaultLevel(LLError::LEVEL_WARN);

    // Widget templates and fonts are cached per process. Exercise each
    // installed appearance in a fresh process, just as on viewer restart.
    const bool check = argc == 3 && std::string_view(argv[1]) == "--check-appearance";
    const std::string theme = check ? argv[2] : ALViewerTheme::classic;
    if (theme != ALViewerTheme::classic && !ALViewerTheme::isStudio(theme)) return 2;
    init_llui(theme);
    if (check) return checkAppearance(theme);

    // All of these are off by default so the usual run stays silent.
    //
    // "--params" fingerprints every widget's parameter block. Reworking
    // LLInitParam must leave this byte-identical, so it is the gate.
    //
    // "--census" reports what the parameter tables cost, "--sizes" what one
    // instance of each block costs, and "--bench" what building one costs.
    // All three are *expected* to move -- shrinking them is the point --
    // which is why none of them shares a stream with the gate above.
    //
    // "--schema" writes the XSD for the widgets llui itself registers, which
    // is the part of the vocabulary a test in this library can diff. The
    // committed one covers the viewer's widgets too and is written from the
    // XUI Studio. "--attributes <dir>" asks the same model about every
    // attribute the files under a directory write.
    for (int i = 1; i < argc; ++i)
    {
        const std::string arg(argv[i]);
        if (arg == "--params")
        {
            ALParamFingerprint::collect(std::cout);
        }
        else if (arg == "--sizes")
        {
            std::cout << ALParamFingerprint::sizes();
        }
        else if (arg == "--census")
        {
            std::cout << ALParamFingerprint::census();
        }
        else if (arg == "--bench")
        {
            std::cout << ALParamFingerprint::bench();
        }
        else if (arg == "--schema")
        {
            std::cout << ALXUISchema::get().asXSD();
        }
        else if (arg == "--attributes" && i + 1 < argc)
        {
            checkAttributes(argv[++i]);
        }
    }

    return 0;
}
