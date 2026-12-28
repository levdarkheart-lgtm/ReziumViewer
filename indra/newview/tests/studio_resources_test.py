"""Check the real bundled appearance layers and every English floater root."""

from pathlib import Path
import struct
import unittest
import xml.etree.ElementTree as ET


SKINS = Path(__file__).resolve().parents[1] / "skins"
DEFAULT = SKINS / "default"
STUDIO = SKINS / "studio"
MIDNIGHT = SKINS / "studio_midnight"
XUI = Path("xui/en")


def entries(file):
    root = ET.parse(file).getroot()
    return {entry.attrib["name"]: entry for entry in root}


def contrast(a, b):
    def luminance(rgb):
        linear = [v / 12.92 if v <= .04045 else ((v + .055) / 1.055) ** 2.4 for v in rgb[:3]]
        return sum(c * weight for c, weight in zip(linear, (.2126, .7152, .0722)))
    dark, light = sorted([luminance(a), luminance(b)])
    return (light + .05) / (dark + .05)


class StudioResources(unittest.TestCase):
    def test_palettes(self):
        graphite = entries(STUDIO / "colors.xml")
        midnight = entries(MIDNIGHT / "colors.xml")
        tokens = {name for name in graphite if name.startswith("Studio")}
        self.assertSetEqual(tokens, set(midnight))
        original = entries(DEFAULT / "colors.xml")
        for name in graphite.keys() - tokens:
            self.assertIn(name, original)
            self.assertIn(graphite[name].attrib["reference"], tokens)
        for theme in (graphite, midnight):
            colors = {key: list(map(float, theme[key].get("value").split())) for key in tokens}
            for fg, bg in (("Ink", "Surface"), ("Secondary", "Inactive"), ("Ink", "Input"),
                           ("OnAccent", "Accent"), ("Ink", "Selection")):
                self.assertGreaterEqual(contrast(colors["Studio"+fg], colors["Studio"+bg]), 4.5, (fg, bg))

    def test_image_scaling(self):
        textures = entries(STUDIO / "textures/textures.xml")
        for key, entry in textures.items():
            path = Path("textures") / entry.attrib["file_name"]
            for layer in (STUDIO, MIDNIGHT):
                asset = layer / path
                if layer == MIDNIGHT and not asset.exists():
                    asset = STUDIO / path
                with self.subTest(key=key, path=asset):
                    header = asset.read_bytes()[:24]
                    self.assertTrue(header.startswith(b"\x89PNG\r\n\x1a\n"))
                    width, height = struct.unpack(">II", header[16:])
                    if "scale.left" in entry.attrib:
                        l, b, r, t = (int(entry.attrib["scale."+k]) for k in ("left", "bottom", "right", "top"))
                        self.assertTrue(0 <= l < r <= width and 0 <= b < t <= height)
        for key in ("Close", "Minimize", "Collapse", "Restore"):
            self.assertIn("Studio"+key, textures)
            self.assertIn("Studio"+key+"Hover", textures)

    def test_traditional_header_clears_the_login_menu(self):
        menu = ET.parse(DEFAULT / XUI / "menu_login.xml").getroot()
        panel = ET.parse(DEFAULT / XUI / "panel_login.xml").find(".//*[@name='ui_container']")
        logo = panel.find("./icon[@name='rezium_logo']")
        self.assertEqual(2 * int(logo.get("left")) + int(logo.get("width")), int(panel.get("width")))
        bottom = int(menu.get("height")) + 8
        for key in ("rezium_logo", "rezium_title", "rezium_tagline", "text_field_bg1"):
            element = panel.find(f"./*[@name='{key}']")
            top = int(element.get("top"))
            self.assertGreaterEqual(top, bottom, key)
            bottom = top + int(element.get("height"))

    def test_login_controls_share_the_window_palette(self):
        images = entries(STUDIO / "textures/textures.xml")
        for login, common in (("PushButton_Login", "StudioPrimary"), ("PushButton_Sign", "PushButton_Off"),
                              ("Checkbox_Slim_On", "Checkbox_On"), ("Checkbox_Slim_Off", "Checkbox_Off")):
            self.assertEqual(images[login].get("file_name"), images[common].get("file_name"))
        panel = ET.parse(DEFAULT / XUI / "panel_login.xml")
        self.assertEqual(panel.find(".//button[@name='connect_btn']").get("label_color"), "LoginActionLabel")

    def test_window_backgrounds(self):
        backgrounds = entries(STUDIO / "textures/textures.xml")
        widget = ET.parse(STUDIO / XUI / "widgets/floater.xml").getroot()
        windows = 0
        for path in (DEFAULT / XUI).glob("*.xml"):
            override = STUDIO / XUI / path.name
            view = ET.parse(override if override.exists() else path).getroot()
            if view.tag in {"floater", "multi_floater"}:
                windows += 1
                for attr in ("bg_alpha_image", "bg_opaque_image"):
                    self.assertIn(view.get(attr, widget.get(attr)), backgrounds, path.name)
        self.assertGreater(windows, 0)
        print(f"Checked active and inactive backgrounds of {windows} window layouts")

    def test_conversation_icons_and_history(self):
        icons = entries(STUDIO / "textures/textures.xml")
        names = {"Conv_toolbar_hang_up", "Conv_toolbar_expand", "Conv_toolbar_arrow_sw",
                 "Conv_collapse_to_one_line", "Nearby_chat_icon", "Conv_typing"}
        for path in ("floater_im_container.xml", "floater_im_session.xml"):
            for element in ET.parse(DEFAULT / XUI / path).iter():
                overlay = element.get("image_overlay")
                if overlay:
                    names.add(overlay)
        for name in sorted(names):
            with self.subTest(name=name):
                asset = icons[name].get("file_name")
                self.assertTrue(asset.startswith("chrome/") and asset.endswith("@2x.png"))
                size = struct.unpack(">II", (STUDIO / "textures" / asset).read_bytes()[16:24])
                self.assertTrue(all(axis >= 26 and axis % 2 == 0 for axis in size), size)
                self.assertNotIn("scale.left", icons[name].attrib)
        for skin in (STUDIO, MIDNIGHT):
            colors = entries(skin / "colors.xml")
            def rgba(token):
                return list(map(float, colors["Studio"+token].get("value").split()))
            bg = rgba("Inactive")
            self.assertGreater(contrast(rgba("History"), bg), contrast(rgba("Secondary"), bg))
            self.assertGreater(contrast(rgba("History"), bg), 10)
            self.assertLess(contrast(rgba("History"), bg), contrast(rgba("Ink"), bg))

    def test_unknown_chat_sender_uses_round_badge(self):
        images = entries(STUDIO / "textures/textures.xml")
        badge = images["Unknown_Icon"].get("file_name")
        self.assertEqual(badge, images["StudioObjectSender"].get("file_name"))
        original = entries(DEFAULT / "textures/textures.xml")
        self.assertNotEqual(badge, original["Unknown_Icon"].get("file_name"))
        slot = ET.parse(STUDIO / XUI / "panel_chat_header.xml").find("avatar_icon")
        for palette in (STUDIO, MIDNIGHT):
            with self.subTest(palette=palette):
                png = (palette / "textures" / badge).read_bytes()
                width, height = struct.unpack(">II", png[16:24])
                self.assertEqual(width, height)
                self.assertGreaterEqual(width, 2 * int(slot.get("width")))
                self.assertEqual(png[25], 6)  # RGBA

    def test_system_sender_and_notices_use_the_same_retina_badge(self):
        images = entries(STUDIO / "textures/textures.xml")
        badge = images["SL_Logo"].get("file_name")
        self.assertEqual(images["System_Notification"].get("file_name"), badge)
        original = entries(DEFAULT / "textures/textures.xml")
        self.assertNotEqual(badge, original["SL_Logo"].get("file_name"))
        slot = ET.parse(STUDIO / XUI / "panel_chat_header.xml").find("avatar_icon")
        for palette in (STUDIO, MIDNIGHT):
            path = palette / "textures" / badge
            if not path.exists():
                path = STUDIO / "textures" / badge
            png = path.read_bytes()
            width, height = struct.unpack(">II", png[16:24])
            self.assertEqual(width, height)
            self.assertGreaterEqual(width, 2 * int(slot.get("width")))
            self.assertEqual(png[25], 6)  # RGBA

    def test_sign_in_panel_groups_the_controls(self):
        panel = ET.parse(STUDIO / XUI / "panel_progress.xml").find(".//panel[@name='panel4']")
        self.assertEqual(panel.get("background_visible"), "false")
        images = entries(STUDIO / "textures/textures.xml")
        backdrop = images["StudioScrim"].get("file_name")
        for palette in (STUDIO, MIDNIGHT):
            self.assertTrue((palette / "textures" / backdrop).is_file())
        brand = panel.find("./icon[@name='brand']")
        icon = STUDIO / "textures" / images[brand.get("image_name")].get("file_name")
        width, height = struct.unpack(">II", icon.read_bytes()[16:24])
        self.assertEqual(width, height)
        self.assertGreaterEqual(width, 2 * int(brand.get("width")))
        self.assertEqual(panel.find("./text[@name='title_text']").get("font"), "LoginLargeBold")
        self.assertEqual(panel.find(".//progress_bar").get("pulse"), "false")
        for name in ("brand", "title_text", "cancel_btn", "progress_text", "login_progress_bar",
                     "login_percent", "message_text"):
            self.assertIsNotNone(panel.find(f".//*[@name='{name}']"), name)

    def test_sign_in_translations(self):
        # The Studio strings layer is applied after the base language pack.
        # Every overridden key must have a localized entry as well.
        for filename, tag in (("strings.xml", "string"), ("panel_progress.xml", "panel.string")):
            def keys(path):
                return {el.get("name") for el in ET.parse(path / filename).findall(tag)
                        if (el.text or "").strip()}
            expected = keys(STUDIO / XUI)
            for path in (DEFAULT / "xui").iterdir():
                if (path / "strings.xml").is_file():
                    self.assertSetEqual(expected, keys(STUDIO / "xui" / path.name), (filename, path.name))

    def test_chat_group_spacing_and_contrast(self):
        layout = ET.parse(STUDIO / XUI / "widgets/chat_history.xml").getroot()
        header = ET.parse(STUDIO / XUI / layout.get("message_header")).getroot()
        continuation = ET.parse(STUDIO / XUI / layout.get("message_separator")).getroot()
        self.assertEqual(int(continuation.get("height")), 0)
        self.assertGreaterEqual(int(layout.get("top_header_pad")), 5)
        self.assertGreaterEqual(int(layout.get("h_pad")), 10)
        self.assertEqual(int(layout.get("bottom_text_pad")), 10)
        self.assertEqual(layout.get("track_bottom"), "true")
        classic = ET.parse(DEFAULT / XUI / "widgets/chat_history.xml").getroot()
        self.assertIsNone(classic.get("bottom_text_pad"))
        self.assertGreaterEqual(int(header.find("avatar_icon").get("top")), 6)
        for tag in ("avatar_icon", "text[@name='time_box']", "text[@name='user_name']"):
            item = header.find(tag)
            self.assertEqual(2 * int(item.get("top")) + int(item.get("height")), int(header.get("height")))
        for palette in (STUDIO, MIDNIGHT):
            colors = entries(palette / "colors.xml")
            def rgba(token):
                return list(map(float, colors["Studio"+token].get("value").split()))
            self.assertGreater(contrast(rgba("Ink"), rgba("ChatToolbar")), 7)
            self.assertGreater(contrast(rgba("ChatRule"), rgba("Inactive")), 1.15)
            self.assertGreater(contrast(rgba("Separator"), rgba("Inactive")),
                               contrast(rgba("ChatRule"), rgba("Inactive")))

    def test_studio_profile(self):
        layout = ET.parse(STUDIO / XUI / "floater_profile.xml").getroot()
        tabs = layout.find("./panel/tab_container")
        self.assertEqual(tabs.get("fill_width"), "true")
        original = ET.parse(DEFAULT / XUI / "floater_profile.xml")
        self.assertEqual([p.get("class") for p in tabs],
                         [p.get("class") for p in original.find("./panel/tab_container")])
        self.assertEqual(original.find("./panel/tab_container/panel").get("filename"),
                         "panel_profile_secondlife.xml")
        bio = ET.parse(STUDIO / XUI / tabs[0].get("filename"))
        header = bio.find("./panel[@name='studio_identity']")
        self.assertLessEqual(int(header.get("height")), int(tabs.get("top")))
        photo = header.find(".//profile_image")
        self.assertEqual(photo.get("circular"), "true")
        self.assertEqual(photo.get("interactable"), "true")
        self.assertEqual(photo.get("width"), photo.get("height"))
        controls = [header.find(f"./*[@name='{n}']") for n in
                    ("studio_message", "studio_friend", "agent_actions_menu")]
        for left, right in zip(controls, controls[1:]):
            self.assertGreaterEqual(int(right.get("right")) - int(right.get("width")) -
                                    int(left.get("right")), 6)
        name = header.find("./text[@name='display_name']")
        self.assertEqual(name.get("use_ellipses"), "true")
        self.assertGreaterEqual(int(layout.get("min_width")) + int(name.get("right")) -
                                int(name.get("left")), 180)
        for key in ("show_in_search", "hide_age", "save_description_changes",
                    "discard_description_changes", "sl_description_edit", "partner_link",
                    "studio_copy", "clipboard_avatar_params", "studio_empty_groups",
                    "can_see_online", "cant_see_online", "can_see_on_map", "cant_see_on_map",
                    "can_edit_objects", "cant_edit_objects"):
            self.assertIsNotNone(bio.find(f".//*[@name='{key}']"), key)
        self.assertEqual(bio.find(".//group_list").get("show_selection_border"), "false")
        group = ET.parse(STUDIO / XUI / "panel_studio_profile_group.xml")
        self.assertEqual(group.find("./icon[@name='group_badge']").get("height"), "32")
        for key in ("info_btn", "profile_btn", "visibility_show_btn", "visibility_hide_btn", "notices_btn"):
            self.assertIsNotNone(group.find(f"./button[@name='{key}']"))

    def test_studio_places(self):
        places = ET.parse(STUDIO / XUI / "panel_places.xml")
        self.assertEqual(places.find(".//tab_container").get("fill_width"), "true")
        self.assertEqual(places.find(".//filter_editor").get("search_button_visible"), "true")
        for key in ("map_btn", "teleport_btn", "close_btn", "save_btn", "cancel_btn", "trash_btn",
                    "options_gear_btn", "sorting_menu_btn", "add_menu_btn", "overflow_btn"):
            self.assertIsNotNone(places.find(f".//*[@name='{key}']"), key)
        footer = places.find(".//layout_panel[@name='studio_places_actions']")
        for key in ("studio_map", "studio_details", "studio_teleport"):
            self.assertEqual(footer.find(f"./button[@name='{key}']").get("enabled"), "false")
        menu = ET.parse(STUDIO / XUI / "menu_teleport_history_item.xml")
        for event in ("on_click", "on_enable"):
            self.assertIsNotNone(menu.find(f".//{event}[@parameter='clear_history']"))
        item = ET.parse(STUDIO / XUI / "panel_teleport_history_item.xml").getroot()
        pin = item.find("./icon[@name='landmark_icon']")
        self.assertEqual(pin.get("image_name"), "StudioChatLocation")
        self.assertEqual(int(pin.get("height")) + 2 * int(pin.get("top")), int(item.get("height")))
        time = item.find("./text[@name='timestamp']")
        for key in ("region", "studio_region"):
            label = item.find(f"./text[@name='{key}']")
            self.assertEqual(label.get("use_ellipses"), "true")
            self.assertGreaterEqual(int(time.get("right")) - int(time.get("width")) -
                                    int(label.get("right")), 8)
        history = ET.parse(STUDIO / XUI / "panel_teleport_history.xml")
        sections = history.findall(".//flat_list_view")
        self.assertGreater(len(sections), 1)
        for section in sections:
            self.assertEqual(section.get("show_selection_border"), "false")
        self.assertIsNone(ET.parse(DEFAULT / XUI / "panel_places.xml").find(".//*[@name='studio_places_actions']"))

    def test_studio_landmarks_and_history_order(self):
        menu = ET.parse(STUDIO / XUI / "menu_teleport_history_gear.xml")
        for key in ("sort_name", "sort_recent"):
            for event in ("on_click", "on_check"):
                self.assertIsNotNone(menu.find(f".//menu_item_check.{event}[@parameter='{key}']"))
        for key in ("expand_all", "collapse_all"):
            self.assertIsNotNone(menu.find(f".//menu_item_call.on_click[@parameter='{key}']"))
        images = entries(STUDIO / "textures/textures.xml")
        for name, icon in (("favorites", "StudioFavorite"), ("landmarks", "StudioLandmark")):
            panel = ET.parse(STUDIO / XUI / f"panel_{name}.xml").find("places_inventory_panel")
            self.assertEqual(panel.get("allow_multi_select"), "true")
            side = int(panel.get("item.icon_width"))
            self.assertGreaterEqual(int(panel.get("item.item_height")) - side, 8)
            for key in (icon, icon + "Visited"):
                for theme in (STUDIO, MIDNIGHT):
                    image = (theme / "textures" / images[key].get("file_name")).read_bytes()
                    self.assertEqual(struct.unpack(">II", image[16:24]), (2 * side, 2 * side))

    def test_profile_photo(self):
        layout = ET.parse(STUDIO / XUI / "floater_profile_texture.xml").getroot()
        self.assertEqual(layout.get("can_close"), "true")
        self.assertIsNotNone(layout.find("./panel/profile_image[@name='profile_pic']"))
        self.assertEqual(layout.find("text[@name='source_value']").get("parse_urls"), "false")
        for field in ("date_label", "date_value"):
            self.assertEqual(layout.find(f"./text[@name='{field}']").get("visible"), "false")
        frame = layout.find("./panel[@name='photo_frame']")
        self.assertGreater(int(frame.get("bottom")) * -1, 49)
        self.assertGreaterEqual(int(layout.get("min_width")) - 142 - 15, 150)

    def test_studio_location_header(self):
        layout = ET.parse(STUDIO / XUI / "panel_chat_header.xml")
        name, time = [layout.find(f"./text[@name='{n}']") for n in ("user_name", "time_box")]
        gap = int(time.get("right")) - int(time.get("width")) - int(name.get("right"))
        self.assertEqual(gap, int(time.get("left_pad")))
        self.assertGreaterEqual(gap, 12)
        texture = entries(STUDIO / "textures/textures.xml")["StudioChatLocation"]
        side = 2 * int(layout.find("avatar_icon").get("width"))
        for palette in (STUDIO, MIDNIGHT):
            png = (palette / "textures" / texture.get("file_name")).read_bytes()
            self.assertEqual(struct.unpack(">II", png[16:24]), (side, side))
            self.assertEqual(png[25], 6)

    def test_menu_search_icons(self):
        images = entries(STUDIO / "textures/textures.xml")
        for key in ("StudioMenuSearch", "Conv_toolbar_close"):
            icon = images[key].get("file_name")
            self.assertTrue(icon.endswith("@2x.png"))
            png = (STUDIO / "textures" / icon).read_bytes()
            width, height = struct.unpack(">II", png[16:24])
            self.assertEqual(width, height)
            self.assertGreaterEqual(width, 24)

    def test_studio_conversation_toolbar(self):
        filename = "floater_im_container.xml"
        studio = ET.parse(STUDIO / XUI / filename)
        classic = ET.parse(DEFAULT / XUI / filename)
        for tag in ("menu_button", "button", "layout_panel", "layout_stack"):
            self.assertEqual([e.get("name") for e in studio.iter(tag)],
                             [e.get("name") for e in classic.iter(tag)])
        bar = studio.find(".//*[@name='conversations_pane_buttons_stack']")
        other = ET.parse(DEFAULT / XUI / "floater_im_session.xml").find(".//*[@name='toolbar_panel']")
        self.assertEqual(bar.get("height"), other.get("height"))
        self.assertEqual(bar.get("border_size"), "0")
        for panel in bar:
            self.assertEqual(panel.get("bg_alpha_color"), "StudioChatToolbar")
            self.assertEqual(panel.get("bg_opaque_color"), "StudioChatToolbar")
            for button in panel:
                self.assertEqual(button.get("image_unselected"), "Transparent")
                self.assertEqual(button.get("image_disabled"), "Transparent")
        rail = bar.find("./layout_panel[@name='conversations_pane_buttons_collapsed']")
        toggle = rail.find("./button")
        self.assertEqual(int(rail.get("width")), 2 * int(toggle.get("left")) + int(toggle.get("width")))
        row = ET.parse(STUDIO / XUI / "panel_conversation_list_item.xml").getroot()
        self.assertEqual(rail.get("width"), row.get("height"))
        self.assertEqual(row.find("./icon").get("image_name"), "StudioNearbyChat")
        icons = entries(STUDIO / "textures/textures.xml")
        for icon in ("StudioSidebarShow", "StudioSidebarHide", "StudioPaneShow", "StudioPaneHide"):
            asset = icons[icon].get("file_name")
            self.assertTrue(asset.endswith("@2x.png"))
            self.assertEqual(struct.unpack(">II", (STUDIO / "textures" / asset).read_bytes()[16:24]), (36, 36))
        for skin in (STUDIO, MIDNIGHT):
            path = skin / "textures" / icons["StudioNearbyChat"].get("file_name")
            self.assertEqual(struct.unpack(">II", path.read_bytes()[16:24]), (64, 64))
            colors = entries(skin / "colors.xml")
            rgb = lambda key: list(map(float, colors[key].get("value").split()))
            self.assertGreater(contrast(rgb("StudioUnread"), rgb("StudioChatToolbar")), 4.5)

    def test_conversation_selection_ring(self):
        session = ET.parse(STUDIO / XUI / "widgets/conversation_view_session.xml").getroot()
        panel = ET.parse(STUDIO / XUI / "panel_conversation_list_item.xml").getroot()
        row = int(session.get("item_height"))
        self.assertEqual(row, int(panel.get("height")))
        for tag in ("avatar_icon", "group_icon", "icon[@name='nearby_chat_icon']"):
            slot = panel.find(tag)
            self.assertEqual(int(slot.get("width")), int(slot.get("height")))
            for axis in ("top", "left"):
                self.assertEqual(row, 2 * int(slot.get(axis)) + int(slot.get("width")))
                self.assertGreaterEqual(int(slot.get(axis)), 4)
        self.assertEqual(session.get("selection_image"), "StudioConversationRing")
        ring = entries(STUDIO / "textures/textures.xml")[session.get("selection_image")]
        png = (STUDIO / "textures" / ring.get("file_name")).read_bytes()
        self.assertEqual(struct.unpack(">II", png[16:24]), (2 * (row - 2),) * 2)
        self.assertEqual(png[25], 6)

    def test_portrait_placeholder(self):
        image = entries(STUDIO / "textures/textures.xml")["StudioPortrait"]
        self.assertEqual(image.get("preload"), "true")
        for palette in (STUDIO, MIDNIGHT):
            with self.subTest(palette=palette):
                png = (palette / "textures" / image.get("file_name")).read_bytes()
                self.assertEqual(struct.unpack(">II", png[16:24]), (128, 128))
                self.assertEqual(png[25], 6)

    def test_notification_geometry(self):
        for name, icon, detail in (("stream_info", "music_icon", "stream_details"),
                                   ("online_status", "avatar_icon", "presence_label")):
            root = ET.parse(STUDIO / XUI / f"panel_{name}_toast.xml").getroot()
            def box(key):
                child = root.find(f"./*[@name='{key}']")
                top, height = (int(child.get(attr)) for attr in ("top", "height"))
                return int(child.get("left")), top, top + height
            x, y, bottom = box(icon)
            title_x, top, baseline = box("message")
            detail_x, start, end = box(detail)
            self.assertEqual(y + bottom, int(root.get("height")))
            self.assertEqual(title_x - (x + bottom - y), x)
            self.assertEqual(top, y)
            self.assertEqual(detail_x, title_x)
            if name == "online_status":
                dot = root.find("./icon[@name='presence']")
                self.assertEqual(int(dot.get("left")) + int(dot.get("width")), x + bottom - y)
                self.assertEqual(int(dot.get("top")) + int(dot.get("height")), bottom)
                self.assertEqual(dot.get("image_name"), "StudioPresenceBadge")
            self.assertGreaterEqual(start, baseline)
            self.assertLessEqual(abs(end - bottom), 1)
            for item in ("message", detail):
                text = root.find(f"./text[@name='{item}']")
                self.assertEqual(int(text.get("right")), -x)
                self.assertEqual(text.get("use_ellipses"), "true")
        chat = ET.parse(STUDIO / XUI / "panel_chat_item.xml")
        portrait = chat.find("avatar_icon")
        margin = int(portrait.get("left"))
        self.assertEqual(int(chat.find("text_chat").get("left")), 2 * margin + int(portrait.get("width")))

    def test_media_controls(self):
        bar = ET.parse(DEFAULT / XUI / "panel_status_bar.xml")
        textures = entries(DEFAULT / "textures/textures.xml")
        for key, image in (("parcel_music_btn", "ParcelMusic"), ("media_toggle_btn", "NearbyMedia")):
            button = bar.find(f"./button[@name='{key}']")
            for state in ("selected", "unselected", "pressed", "disabled"):
                self.assertEqual(button.get("image_" + state), image)
            png = (DEFAULT / "textures" / textures[image].get("file_name")).read_bytes()
            self.assertEqual(struct.unpack(">II", png[16:24]), (64, 64))
        self.assertEqual(bar.find("./button[@name='media_toggle_btn']").get("is_toggle"), "true")
        panel = ET.parse(STUDIO / XUI / "panel_nearby_media.xml")
        for key in ("more_btn", "all_nearby_media_enable_btn"):
            button = panel.find(f".//button[@name='{key}']")
            self.assertEqual((button.get("visible"), button.get("enabled")), ("false", "false"))
        self.assertIsNone(panel.find(".//*[@function='MediaListCtrl.EnableAll']"))
        self.assertIsNotNone(panel.find(".//*[@function='MediaListCtrl.DisableAll']"))
        stack = panel.find(".//layout_stack[@name='media_controls']")
        for cell in stack:
            self.assertEqual(cell.get("height"), stack.get("height"))
            child = cell[0]
            self.assertLessEqual(int(child.get("top")) + int(child.get("height")), int(cell.get("height")))
            self.assertLessEqual(int(child.get("left")) + int(child.get("width")), int(cell.get("width")))
            self.assertIsNotNone(child.find("./*[@function]"))

    def test_portrait_and_folder_slots(self):
        for name in ("avatar_list_item", "conversation_list_item", "chat_header"):
            root = ET.parse(STUDIO / XUI / f"panel_{name}.xml").getroot()
            avatar = root.find("avatar_icon")
            side = int(avatar.get("width"))
            self.assertEqual(side, int(avatar.get("height")))
            self.assertGreaterEqual(side, 30)
            self.assertEqual(side + 2 * int(avatar.get("top")), int(root.get("height")))
        for kind in ("folder_view_item", "inbox_folder_view_item", "inbox_folder_view_folder"):
            item = ET.parse(STUDIO / XUI / "widgets" / f"{kind}.xml").getroot()
            self.assertEqual(int(item.get("icon_width")), 24)
            self.assertEqual(int(item.get("item_height")), 24 + 2 * int(item.get("item_top_pad")))
        textures = entries(STUDIO / "textures/textures.xml")
        for key in ("Inv_FolderOpen", "Inv_FolderClosed", "StudioMusic", "StudioObjectSender", "StudioPresence"):
            png = Path("textures") / textures[key].get("file_name")
            for layer in (STUDIO, MIDNIGHT):
                self.assertTrue((layer / png).is_file(), (key, layer))

    def test_shared_scope_layout(self):
        scope = ET.parse(DEFAULT / XUI / "floater_scopes.xml").getroot()
        label = scope.find("text[@name='scope_layout_label']")
        menu = scope.find("combo_box[@name='scope_layout']")
        log = scope.find("check_box[@name='scope_log']")
        menu_right = int(label.get("left")) + int(menu.get("left_delta")) + int(menu.get("width"))
        log_left = int(scope.get("min_width")) + int(log.get("right")) - int(log.get("width"))
        self.assertGreaterEqual(log_left - menu_right, 8)
        for key in ("clipping", "clipping_pixel"):
            lines = scope.find(f"floater.string[@name='{key}']").text.strip().splitlines()
            self.assertEqual(len(lines), 2)
            for field in ("[RANGE]", "[LOW]", "[HIGH]"):
                self.assertIn(field, lines[0])

    def test_agx_white_slider_can_represent_its_reset_value(self):
        panel = ET.parse(DEFAULT / XUI / "panel_lightbox_look.xml")
        row = panel.find(".//setting_row[@control_name='RenderTonemapAgxWhite']")
        settings = ET.parse(SKINS.parent / "app_settings/settings_alchemy.xml")
        items = list(settings.find("map"))
        key = next(i for i, el in enumerate(items) if el.text == row.get("control_name"))
        setting = list(items[key + 1])
        value = next(i for i, el in enumerate(setting) if el.text == "Value")
        default = float(setting[value + 1].text)
        minimum = float(row.get("min_val"))
        self.assertEqual(minimum, 2.)  # Native AgX shoulder clamps white at two.
        self.assertLessEqual(minimum, default)
        self.assertLessEqual(default, float(row.get("max_val")))
        steps = (default - minimum) / float(row.get("increment"))
        self.assertAlmostEqual(steps, round(steps))
        self.assertAlmostEqual(default, round(default, int(row.get("decimal_digits"))))

    def test_teleport_capsule_geometry(self):
        layout = ET.parse(STUDIO / XUI / "floater_al_progress_view.xml").getroot()
        controls = {item.get("name"): item for item in layout}
        def bounds(key):
            item = controls[key]
            x, y, w, h = (int(item.get(a)) for a in ("left", "top", "width", "height"))
            return x, y, x + w, y + h
        width, height = (int(layout.get(dim)) for dim in ("width", "height"))
        left, top, right, bottom = bounds("bearing")
        center = (left + right) / 2
        self.assertEqual(right - left, bottom - top)
        self.assertEqual(top + bottom, height)
        title, status, cancel = (bounds(key) for key in ("location", "progress_text", "cancel_btn"))
        # Both arcs and their anti-aliasing edge need a clear 48 point square.
        self.assertGreaterEqual(center - 24, 16)
        self.assertGreaterEqual(title[0] - center - 24, 12)
        self.assertEqual(title[::2], status[::2])
        self.assertLessEqual(title[3], status[1])
        self.assertLessEqual(abs(title[1] + status[3] - height), 2)
        self.assertEqual(cancel[1] + cancel[3], height)
        self.assertGreaterEqual(cancel[0] - title[2], 12)
        self.assertEqual(width - cancel[2], 24)
        self.assertEqual(controls["cancel_btn"].get("follows"), "right|top")
        for key in ("location", "progress_text"):
            self.assertEqual(controls[key].get("use_ellipses"), "true")
            self.assertEqual(controls[key].get("word_wrap"), "false")

    def test_shared_contracts(self):
        def layout(name):
            return ET.parse(STUDIO / XUI / name).getroot()
        progress = layout("panel_progress.xml")
        for name in ("panel4", "panel_motd", "progress_text", "title_text", "message_text",
                     "world_preparing", "world_ready", "world_waiting", "signing_in", "stack1",
                     "login_media_panel", "cancel_btn", "login_progress_bar"):
            self.assertEqual(len(progress.findall(f".//*[@name='{name}']")), 1, name)
        travel = layout("floater_al_progress_view.xml")
        self.assertIn("[REGION]", travel.find("./floater.string[@name='loc_fmt']").text)
        self.assertEqual(travel.find("./button[@name='cancel_btn']/button.commit_callback").get("function"), "cancel")
        self.assertIsNone(travel.find("progress_bar"))
        for path in (STUDIO, MIDNIGHT):
            self.assertFalse((path / XUI / "floater_stats.xml").exists())
            self.assertFalse((path / XUI / "widgets/stat_bar.xml").exists())
        chooser = ET.parse(DEFAULT / XUI / "panel_preferences_skins.xml")
        for name in ("classic", "studio", "graphite", "midnight", "login"):
            self.assertEqual(len(chooser.findall(f".//*[@name='theme_{name}']")), 1)


if __name__ == "__main__":
    unittest.main()
