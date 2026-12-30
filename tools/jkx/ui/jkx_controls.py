# Copyright (C) 2026 JKX
"""Classic pause, exit, binding panels and campaign menu labels."""
from __future__ import annotations

from slider import slider_part
import build_retained_screens as ui
from remastered_hud_base import AND, NOT, OR, HudDocument, S, num, op, play, sel, tr


def cursor_document() -> dict:
    """ui.shader cursor stages, painted above the native bitmap labels."""
    doc = HudDocument("jkx.classic_cursor")
    academy = S(doc.boolean("academy"))
    x, y, w, h = [S(doc.number(k)) for k in "xywh"]
    stretch = S(doc.number("stretch", 1))
    layers = []
    for layer, suffix in enumerate(("cursor1.tga", "cursor2.jpg", "cursor3.jpg")):
        name = f"stage{layer}"
        props = {"position": ui.keyword("absolute"), "image-color": ui.colour([1, 1, 1, 1])}
        width, height = (op("*", w, stretch), op("*", h, stretch)) if layer == 1 else (w, h)
        left = op("+", x, op("*", .5, op("-", w, width)))
        top = op("+", y, op("*", .5, op("-", h, height)))
        for prop, value, extent in (("left", left, 640), ("top", top, 480),
                                    ("width", width, 640), ("height", height, 480)):
            props[prop] = ui.length(0, "%")
            doc.bind(name + "." + prop, name, prop, op("*", value, 100 / extent))
        if layer:
            props["image-blend"] = ui.keyword("additive")
            light = S(doc.number("light" if layer == 1 else "flare", .5))
            doc.bind(name + ".tint", name, "image-color", [light, light, light, 1])
        jo = "textures/jk2/gfx/menus/" + suffix
        if layer == 2:
            props["display"] = ui.keyword("none")
            doc.show(name, NOT(academy))
        else:
            doc.bind(name + ".image", name, "image", sel(academy, "textures/jk3/gfx/menus/" + suffix, jo))
        layers.append(ui.picture(name, jo, props, fit="fill"))
    return doc.build(ui.group("pointer-root", ui.FULL, layers))


def failure_document() -> dict:
    """CG_MissionFailed and Academy missionfailed.menu over the death camera."""
    from labels import classic_label
    from remastered_hud_base import u
    doc = HudDocument("jkx.mission_failed")
    academy = S(doc.boolean("academy"))
    reason = S(doc.string("reason"))
    outcast = []
    for key, text, y, size in (("heading", "#str_90067100", 230, 24),
                               ("reason", "#str_230007", 260, 24),
                               ("reload", "#str_90067102", 450, 18)):
        name = "outcast-" + key
        ink = [0, 1, 1, 1] if key == "reload" else [.835, .015, .015, 1]
        label = classic_label(name, text, (0, y, 640, size), u(size), ink, face="lowpixel")
        doc.bind(name + ".y", name, "top", op("*", u(1), S(doc.number(key + "Y", y))))
        for prop in ("font-size", "line-height", "height"):
            doc.bind(name + "." + prop, name, prop, op("*", u(1), S(doc.number(key + "Size", size))))
        if key == "reason":
            doc.bind(name + ".text", name, "text", reason)
        outcast.append(label)

    choice = S(doc.number("choice", -1))
    count = S(doc.number("rows", 3))
    pulse = S(doc.number("pulse", 1))
    layers = []
    for name, x, y, w, h in (("top", 50, 10, 540, 80), ("bottom", 170, 380, 300, 95)):
        props = ui.absolute(left=u(x), top=u(y), width=u(w), height=u(h))
        props["background-color"] = ui.colour([.015, .015, .229, .5])
        layers.append(ui.group(name, props, []))
    props = ui.absolute(left=u(170), top=u(378), width=u(300), height=u(24))
    props["display"] = ui.keyword("none")
    doc.show("focus", op(">=", choice, 0))
    doc.bind("focus.top", "focus", "top", op("*", u(1), op("+", 378, op("*", choice, 20))))
    doc.bind("focus.art", "focus", "image", S(doc.string("glow")))
    layers.append(ui.picture("focus", "_white", props, fit="fill"))
    red = [1, 0, 0, 1]
    gold = [1, .682, 0, 1]
    layers.append(classic_label("academy-heading", "#str_91130400", (0, 19, 640, 40), u(32), red, face="lowpixel"))
    layers.append(classic_label("academy-reason", "#str_230007", (0, 59, 640, 31), u(22.4), red, face="lowpixel"))
    doc.bind("academy-reason.text", "academy-reason", "text", reason)
    for i in range(4):
        name = f"row{i}"
        y = 380 + 20 * i
        active = op("==", choice, i)
        label = classic_label(name, f"#str_{91001015 + i}", (170, y, 300, 20), u(18), gold, face="lowpixel")
        label["properties"]["display"] = ui.keyword("none")
        doc.show(name, op(">", count, i))
        doc.bind(name + ".y", name, "top", op("*", u(1), S(doc.number(name + "Y", y))))
        doc.bind(name + ".tint", name, "color", [sel(active, pulse, channel) for channel in gold])
        layers.append(label)
    layers.append(classic_label("caption", "#str_230007", (4, 458, 632, 22), u(18), [1, .682, 0, .8], face="lowpixel"))
    doc.bind("caption.text", "caption", "text", S(doc.string("caption")))
    doc.show("outcast", NOT(academy))
    doc.show("academy", academy)
    canvas = ui.group("failure-canvas", {
        **ui.absolute(left=ui.length(50, "%"), top=ui.length(50, "%"), width=u(640), height=u(480)),
        "margin-left": ui.length(-u(320)), "margin-top": ui.length(-u(240)),
    }, [ui.group("outcast", {**ui.FULL, "display": ui.keyword("none")}, outcast), ui.group("academy", {**ui.FULL, "display": ui.keyword("none")}, layers)])
    return doc.build(ui.group("failure-root", ui.FULL, [canvas]), {"canvas": {"height": u(480), "minWidth": u(640)}})


def _control_roles():
    """Persistent menu identities in paint order, including editable fields."""
    yield from (f"pause{i}" for i in range(12))
    yield from (f"quit{i}" for i in range(12))
    yield from (f"tab{i}" for i in range(13, 0, -1))
    for i in range(15):
        yield f"action{i}"
        yield f"value{i}"
    yield from ("capture", "help", "quitHelp")
    # SetupFocusRows maps to itemDefs across all settings tabs. Values and
    # secondary lines are distinct from the caption for each item.
    for i in range(66):
        if i == 64:
            yield from (f"mod{n}" for n in range(10))
            continue
        key = "setup_back" if i == 34 else f"setup{i}"
        yield key
        if i in (12, 30, 35):
            yield key + "Second"
        # Only multi itemDefs have a separate value column. Reserving one
        # on buttons and sliders would exceed the 4096-state document limit.
        if i in (9, 10, 29) or 17 <= i <= 27 or 37 <= i <= 40 or 42 <= i <= 53 or 55 <= i <= 62:
            yield key + "Value"
    yield from ("setupHelp", "driverDone", "vendor", "version", "formatTitle", "format")
    yield from (f"extension{i}" for i in range(44))
    yield from ("vidwarn_title", "vidwarn_text1", "vidwarn_text2", "vidwarn_yes", "vidwarn_no", "warningHelp")
    yield from ("confirmTitle", "confirmSlot", "confirmNo", "confirmYes", "storage0",
                "fieldLabel", "fieldValue", "caret")
    for i in range(14):
        yield f"slot{i}"
        yield f"date{i}"
    yield "saveMap"
    yield from (f"storage{i}" for i in range(4, 9))
    yield "storageHelp"
    # Arena popups reuse the strip. Lists address visible rows, not server indices.
    for i in range(11):
        yield f"about{i}"
        if i < 10:
            yield f"aboutValue{i}"
    yield from (f"join{i}" for i in range(8))
    yield from ("vote0", "vote1")
    yield from (f"callvote{i}" for i in range(16) if i not in (10, 13))
    yield from (f"proposal{i}" for i in range(7))
    yield from ("proposalValue", "proposalHint", "ruleHeader", "ruleBackLabel",
                "ruleTitles", "ruleMoves", "ruleType", "ruleHint")
    yield from (f"ruleItem{i}" for i in range(15))
    yield from (f"ruleLine{i}" for i in range(16))


def _campaign_labels(doc, roles=None, *, shadow=False):
    """Converted itemDef positions are in the same 640x480 space as the hit boxes."""
    layers = []
    for role in _control_roles() if roles is None else roles:
        key = "label." + role
        name = "campaign-" + role + ("-shadow" if shadow else "")
        props = {**ui.typeface("lowpixel", 24, 24, [1, 1, 1, 1]),
                 "position": ui.keyword("absolute"), "display": ui.keyword("none"),
                 "text-align": ui.keyword("left"), "white-space": ui.keyword("nowrap"),
                 "overflow": ui.keyword("hidden"), "text-overflow": ui.keyword("ellipsis"),
                 "pointer-events": ui.keyword("none")}
        text = S(doc.string(key + ".text"))
        doc.show(name, op("!=", text, ""))
        align = S(doc.number(key + ".align"))
        x, y, width = (S(doc.number(key + "." + part)) for part in ("x", "y", "width"))
        left = op("-", x, sel(op("==", align, 1), op("*", .5, width), sel(op("==", align, 2), width, 0)))
        size = S(doc.number(key + ".size", 16))
        if shadow:
            # RE_Font_DrawString rounds the shadow offset in virtual units.
            offset = op("floor", op("+", .5, op("*", .075, size)))
            left, y = op("+", left, offset), op("+", y, offset)
        for prop, value, extent in (("left", left, 640), ("top", y, 480), ("width", width, 640)):
            props[prop] = ui.length(0, "%")
            doc.bind(name + "." + prop, name, prop, op("*", 100 / extent, value))
        for prop in ("font-size", "line-height"):
            doc.bind(name + "." + prop, name, prop, op("*", 1.5, size))
        doc.bind(name + ".align", name, "text-align",
                 sel(op("==", align, 1), "center", sel(op("==", align, 2), "right", "left")))
        ink = [S(doc.number(f"{key}.ink{n}", 1)) for n in range(4)]
        doc.bind(name + ".ink", name, "color", [.15, .15, .15, ink[3]] if shadow else ink)
        doc.bind(name + ".text", name, "text", text)
        layers.append(ui.label(name, "#str_230007", props))
    return layers


def controls_document() -> dict:
    doc = HudDocument("jkx.classic_controls")
    academy = S(doc.boolean("academy"))
    multiplayer = S(doc.boolean("multiplayer"))
    pause = S(doc.boolean("pause"))
    quit_phase = S(doc.number("quit"))
    quit_focus = S(doc.number("quitFocus", -1))
    storage = S(doc.number("storage"))
    storage_focus = S(doc.number("storageFocus", -1))
    storage_row = S(doc.number("storageRow", -1))
    storage_thumb = S(doc.number("storageThumb"))
    storage_confirm = S(doc.boolean("storageConfirm"))
    storage_yes = S(doc.boolean("storageYes"))
    storage_preview = S(doc.boolean("storageHasPreview"))
    setup = S(doc.number("setup"))
    setup_dirty = S(doc.boolean("setupDirty"))
    setup_anisotropy = S(doc.boolean("setupAnisotropyVisible"))
    warning = op("==", setup, 7)
    setup_eax = S(doc.boolean("setupEax"))
    setup_focus = S(doc.number("setupFocus", -1))
    about = S(doc.boolean("about"))
    join = S(doc.boolean("join"))
    join_strip = S(doc.number("joinStrip", -1))
    join_current = S(doc.number("joinCurrent", -1))
    vote = S(doc.boolean("vote"))
    vote_focus = S(doc.number("voteFocus", -1))
    call_vote = S(doc.boolean("callVote"))
    call_tab = S(doc.number("callTab"))
    call_focus = S(doc.number("callFocus", -1))
    call_row = S(doc.number("callRow", -1))
    call_thumb = S(doc.number("callThumb"))
    call_exited = S(doc.boolean("callBorderExited"))
    siege = S(doc.boolean("siege"))
    group = S(doc.number("group"))
    focus = S(doc.number("focus"))
    waiting = S(doc.boolean("waiting"))
    doc.number("focusPulse", 1)
    rules_page = S(doc.number("rulesPage", -1))
    rules = op(">=", rules_page, 0)
    topics = op(">", rules_page, 0)
    moves = op("==", rules_page, 5)
    groups = []

    def picture(name, image, x, y, width, height, *, additive=False, tint=(1, 1, 1, 1), show=None):
        props = ui.absolute(ui.length(x * 100 / 640, "%"), ui.length(y * 100 / 480, "%"),
                            ui.length(width * 100 / 640, "%"), ui.length(height * 100 / 480, "%"))
        props["image-color"] = ui.colour(list(tint))
        # ui.shader uses GL_ONE, GL_ONE for the Outcast settings panel.
        # Its opaque JPEG carries light only, including on the Rules pages.
        # These declarations own the additive base and four scrolling static
        # stages. A second additive image wrapper would flatten the material.
        if image in ("menu_buttonback", "menu_blendbox", "menu_blendbox2"):
            additive = False
        if additive or image == "menu_box1":
            props["image-blend"] = ui.keyword("additive")
        if image:
            doc.bind(name + ".image", name, "image", S(doc.string(image)))
        if show is not None:
            props["display"] = ui.keyword("none")
            doc.show(name, show)
        if not image:
            props["background-color"] = props.pop("image-color")
            return ui.group(name, props)
        if image in ("menu_side_text", "menu_side_text_right"):
            # Academy's side lettering scrolls at .025 repeats per second.
            props["image-offset-y"] = num(0)
            track = tr(name, "image-offset-y", [(0, num(0)), (40000, num(1))])
            doc.joins.append(play(doc.timeline(name + "-scroll", 40000, [track], iterations=0, essential=True)))
        return ui.picture(name, "_white", props, fit="fill")

    def panel(name, x, y, w, h, *, fill=(0, 0, .6, .5), border=(0, 0, .6, 1)):
        # Item_SetScreenCoords adds the item border before Window_Paint
        # insets the fill. Keep the four outlines one virtual pixel wide.
        return [
            picture(name + "-fill", None, x + 1, y + 1, w - 2, h - 2, tint=fill),
            picture(name + "-top", None, x, y, w, 1, tint=border),
            picture(name + "-bottom", None, x, y + h - 1, w, 1, tint=border),
            picture(name + "-left", None, x, y + 1, 1, h - 2, tint=border),
            picture(name + "-right", None, x + w - 1, y + 1, 1, h - 2, tint=border),
        ]

    def listbox(name, x, top, width, height, border, hot, active, row, thumb, *,
                campaign=False, outcast=False, exited=None):
        layers = panel(name + "-list", x, top, width, height, fill=(0, 0, .5, .25), border=border)
        if exited is not None:
            # Kick's mouseExit changes the initial border to opaque grey.
            border = [sel(exited, cold, initial) for cold, initial in zip((.5, .5, .5, 1), border)]
        tint = [sel(hot, hover, normal) for hover, normal in zip(active, border)]
        for edge in layers[1:]:
            doc.bind(edge["id"] + ".tint", edge["id"], "background-color", tint)
        left = x + width - 17
        step = 16 if campaign else 15
        count = (height - 2) // step
        # Item_ListBox_Paint places the JO campaign strip six pixels
        # below its text row. Academy adds two pixels to its height.
        cursor_top = top + (7 if campaign and outcast else 3)
        cursor_height = step + (2 if campaign and not outcast else 0)
        layers.extend([
            picture(name + "-up", "scrollbar_arrow_up_a", left, top + 1, 16, 16),
            picture(name + "-track", "scrollbar", left, top + 16, 16, height - 31, additive=True),
            picture(name + "-down", "scrollbar_arrow_dwn_a", left, top + height - 17, 16, 16),
            picture(name + "-thumb", "scrollbar_thumb", left, top + 17, 16, 16, additive=True),
            picture(name + "-cursor", None, x + 3, cursor_top, width - 20, cursor_height,
                    tint=(.5, .5, .5, .5) if campaign else (.1, .1, .7, .5),
                    show=AND(op(">=", row, 0), op("<", row, count))),
        ])
        doc.bind(name + "-thumb.top", name + "-thumb", "top", op("*", thumb, 100 / 480))
        cursor = op("+", cursor_top, op("*", row, step))
        doc.bind(name + "-cursor.top", name + "-cursor", "top", op("*", cursor, 100 / 480))
        return layers

    def state_rect(key):
        return tuple(S(doc.number(key + suffix)) for suffix in "XYWH")

    def positioned(name, image, bounds, visible, additive=False):
        for prop, value, scale in zip(("left", "top", "width", "height"), bounds, (640, 480, 640, 480)):
            doc.bind(name + "." + prop, name, prop, op("*", value, 100 / scale))
        return picture(name, image, 0, 0, 16, 16, show=visible, additive=additive)

    def percent(value, span):
        return ui.length(value * 100 / span, "%")

    def slider(name, layers, state, x, y, active, visible):
        # Item_Slider_Paint uses the label's right edge + 8. The PC campaign
        # thumb is level with the bar, while MP extends it two units each way.
        mp = name.endswith("mp")
        span = 96 if mp else 128
        for image in ("slider", "sliderthumb"):
            node = f"{name}-{state}-{image}"
            thumb = image == "sliderthumb"
            top = y + (-2 if thumb else 0) if mp else y + 2
            bounds = ui.absolute(percent(x - 6 if thumb else x, 640), percent(top, 480),
                                 percent(12 if thumb else span, 640), percent(20 if mp and thumb else 16, 480))
            layers.append(slider_part(node, bounds, thumb, doc, show=visible, focus=active,
                                      academy=name.startswith("jk3")))
            if thumb:
                left = op("+", x - 6, op("*", S(doc.number(state)), span))
                doc.bind(node + ".left", node, "left", op("*", left, 100 / 640))

    def section(name, condition, layers):
        doc.show(name, condition)
        groups.append(ui.group(name, {**ui.FULL, "display": ui.keyword("none")}, layers))

    def page(name, condition, layers, title, slider_layout):
        heading = (.549, .854, 1, 1) if name in ("jk3sp", "jk3mp") else (1, 1, 1, 1)
        layers.append(picture(name + "-title", "menu_blendbox", *title, additive=True, tint=heading))
        # MouseEnter selects a separate named glow, sometimes offset from the hit area.
        bounds = state_rect("controlGlow")
        active = op(">", bounds[2], 0)
        side = S(doc.boolean("controlSide"))
        layers.append(positioned(name + "-tab", "menu_blendbox2", bounds, AND(active, side), True))
        layers.append(positioned(name + "-strip", "menu_blendbox", bounds, AND(active, NOT(side)), True))
        x, sensitivity_y, threshold_y = slider_layout
        for state, pos in (("sensitivity", sensitivity_y), ("threshold", threshold_y)):
            slider(name, layers, state, x, pos, S(doc.boolean(state + "Focus")), op("==", group, 8))
        section(name, AND(condition, NOT(pause), NOT(rules)), layers)

    # Item_Model_Paint insets the square by one unit on each side.
    def logo(name, x, y, side):
        doc.show(name, S(doc.boolean("hasLogo")))
        return {"id": name, "type": "model",
                "properties": {**ui.absolute(ui.length((x+1)*100/640, "%"), ui.length((y+1)*100/480, "%"),
                                             ui.length((side-2)*100/640, "%"), ui.length((side-2)*100/480, "%")),
                               "display": ui.keyword("none"), "pointer-events": ui.keyword("none")},
                "scene": {"parts": [{"model": S(doc.string("logoModel"))}], "lights": [],
                          "origin": [S(doc.number("logo" + key)) for key in "XYZ"],
                          "camera": [0, 0, 0], "rotation": [0, S(doc.number("logoYaw")), 0], "fov": 45}}

    def halo(name, material, x, y, side, glow):
        props = ui.absolute(ui.length(x*100/640, "%"), ui.length(y*100/480, "%"),
                            ui.length(side*100/640, "%"), ui.length(side*100/480, "%"))
        props["image-color"] = ui.colour([1, 1, 1, 1])
        doc.bind(name + ".tint", name, "image-color", [glow, glow, glow, 1])
        doc.bind(name + ".image", name, "image", S(doc.string(material)))
        return ui.picture(name, "_white", props, fit="fill")

    # ui/ingame.menu shares the campaign artwork with ingamecontrols.menu.
    # Keep the Academy side lettering on the same timeline between pages.
    outcast_sp = AND(NOT(academy), NOT(multiplayer))
    academy_sp = AND(academy, NOT(multiplayer))
    # ingame.menu shows the full saber. Every campaign child menu dims it.
    pause_root = AND(pause, op("==", quit_phase, 0), op("==", storage, 0), op("==", setup, 0))
    saber = sel(pause_root, 1, .8)
    doc.bind("saber.tint", "saber", "image-color", [saber, saber, saber, 1])
    section("outcast-backdrop", outcast_sp, [
        picture("frame", "menu1", 0, 0, 640, 480),
    ])
    section("outcast-art", outcast_sp, [
        picture("saber", "menu3", 30, 0, 90, 480, additive=True, tint=(.8, .8, .8, 1)),
        picture("outcast", "menu4", 143, 12, 470, 93),
        halo("sweep", "menu2", -425, -185, 1000, sel(pause_root, .7, .5)),
        logo("emblem", -123, 48, 400),
        halo("flare", "menu2b", -225, 15, 600, sel(pause_root, .3, .25)),
        picture("header", "menu_line", 125, 136, 500, 4),
    ])
    academy_art = AND(academy, OR(NOT(multiplayer), rules))
    section("academy-backdrop", academy_art, [
        picture("center", "main_centerblue", 156, 154, 320, 240),
        # Both menu_side_text shaders put the static backing below the
        # scrolling alpha layer, including all six jamp Rules screens.
        picture("left-strip", "menu_side_text_b", 0, 0, 160, 480),
        picture("left-text", "menu_side_text", 0, 0, 160, 480),
        picture("right-strip", "menu_side_text_b", 480, 0, 160, 480),
        picture("right-text", "menu_side_text_right", 480, 0, 160, 480),
        picture("background", "main_background", 0, 0, 640, 480),
    ])
    section("academy-art", academy_art, [
        picture("academy-logo", "jediacademy", 107, 8, 428, 112, show=NOT(moves)),
        picture("left-frame", "menu_boxes_left", 0, 50, 320, 160, show=NOT(moves)),
        picture("right-frame", "menu_boxes_right", 320, 50, 320, 160, show=NOT(moves)),
    ])

    toolbar = S(doc.number("controlToolbar", -1))
    for name, condition, positions in (
        ("jk2sp-pause", outcast_sp, ((115, 115), (245, 115), (375, 115), (505, 115), (115, 444), (495, 444))),
        ("jk3sp-pause", academy_sp, ((7, 126), (170, 126), (340, 126), (502, 126), (255, 444), (455, 444))),
    ):
        section(name, AND(condition, pause, NOT(warning)), [
            picture(f"{name}-{i}", "menu_buttonback", x, y, 130, 24, additive=True,
                    show=AND(op("==", focus, i), op("==", quit_phase, 0)) if i == 4 else op("==", focus, i))
            for i, (x, y) in enumerate(positions)
        ])
        if name == "jk3sp-pause":
            # ingamesetup.menu moves button_glow with setitemrect. The top
            # four actions grow by two units, Back/Exit/Resume stay at 24.
            height = sel(op(">", setup, 0), 26, 24)
            for i in range(4):
                node = f"{name}-{i}"
                doc.bind(node + ".height", node, "height", op("*", height, 100 / 480))

        # Campaign bindings share the in-game toolbar. Resume and Back are
        # separate controls on this page. Outcast decorates the active tab.
        section(name + "-controls", AND(condition, NOT(pause), NOT(rules), NOT(waiting)), [
            picture(f"{name}-shortcut-{i}", "menu_buttonback", x, y, 130, 24, additive=True,
                    show=op("==", toolbar, i))
            for i, (x, y) in enumerate(positions[:5]) if i != 2 or name == "jk3sp-pause"
        ])

    # ingamequit.menu keeps the toolbar and Resume. Both confirmations
    # leave the original choice as a non-interactive label above No and Yes.
    for name, condition, title, left, no, yes, y in (
        ("jk2sp-quit", outcast_sp, (150, 145, 450, 16), 275, 245, 375, 380),
        ("jk3sp-quit", academy_sp, (100, 164, 440, 16), 220, 78, 434, 384),
    ):
        layers = [picture(name + "-title", "menu_blendbox", *title, additive=True,
                          tint=(.549, .854, 1, 1) if name == "jk3sp-quit" else (1, 1, 1, 1))]
        for i, phase in enumerate((1, 1, 2, 2, 4, 4)):
            rect = (left, 210 + 70 * i, 200, 30) if i < 2 else (yes if i % 2 else no, y, 130, 24)
            layers.append(picture(f"{name}-{i}", "menu_buttonback", *rect, additive=True,
                                  show=AND(op("==", quit_phase, phase), op("==", quit_focus, i))))
        section(name, AND(condition, pause, op(">=", quit_phase, 1)), layers)

    # Save and Load keep the campaign frame and toolbar. The thumbnail
    # uses UI_ALLMAPS_SELECTION's owner-draw rectangle beside the list.
    for ja, condition, name in ((False, outcast_sp, "jk2sp-storage"), (True, academy_sp, "jk3sp-storage")):
        visible = AND(condition, pause, op(">=", storage, 1))
        title = (100, 164, 440, 16) if ja else (150, 145, 450, 16)
        section(name, visible, [
            picture(name + "-title", "menu_blendbox", *title, additive=True,
                    tint=(.549, .854, 1, 1) if ja else (1, 1, 1, 1)),
        ])
        rect = (41, 201, 360, 190) if ja else (146, 191, 285, 230)
        border = (0, 0, .8, 1) if ja else (.5, .5, .5, .5)
        active = (1, 1, 1, 1) if ja else (.265, .824, .886, 1)
        layers = listbox(name, *rect, border, op("==", storage_focus, 2), active,
                         storage_row, storage_thumb, campaign=True, outcast=not ja)
        layers.extend(panel(name + "-frame", 436, rect[1], 180, 135,
                            fill=(0, 0, 0, 0), border=border if ja else (.265, .824, .886, .25)))
        layers.append(picture(name + "-preview", "storagePreview", 436, rect[1], 180, 135, show=storage_preview))
        for i in range(3):
            hot = op("==", storage_focus, 4 + i)
            layers.append(picture(f"{name}-action-{i}", "menu_blendbox2", 440, (360 if ja else 350) + i * 25,
                                  190 if ja else 175, 20 if ja else 25, additive=True,
                                  show=hot))
        if ja:
            layers.append(picture(name + "-mods-tab", "menu_blendbox2", 80, 281, 180, 24,
                                  additive=True, show=op("==", setup_focus, 63)))
            layers.append(picture(name + "-back", "menu_buttonback", 59, 444, 130, 24, additive=True,
                                  show=op("==", storage_focus, 8)))
        section(name + "-browser", AND(visible, NOT(storage_confirm)), layers)
        # Delete and overwrite share the campaign Quit answer positions.
        section(name + "-delete", AND(visible, storage_confirm), [
            picture(name + "-no", "menu_buttonback", 78 if ja else 245, 384 if ja else 380,
                    130, 24, additive=True, show=NOT(storage_yes)),
            picture(name + "-yes", "menu_buttonback", 434 if ja else 375, 384 if ja else 380,
                    130, 24, additive=True, show=storage_yes),
        ])

    # Arena ingame.menu is a single strip. Academy swaps Add Bot and
    # Profile, and Siege reuses those slots for chat and objectives.
    strip = [picture("arena-strip", "menu_top_mp", 0, 0, 640, 32)]
    for i in range(9):
        action = i
        if i in (1, 2, 3):
            ordinary = (1, 3, 2)[i - 1]
            action = sel(academy, sel(siege, i + 8, ordinary), i)
        strip.append(picture(f"arena-pause-{i}", "menu_buttonback", 5 + i * 70, 0, 70, 32,
                             additive=True, show=AND(NOT(warning), op("==", focus, action))))
    section("arena-pause", AND(multiplayer, pause), strip)

    # ingame_about.menu and ingame_vote.menu inset their items by the
    # window border. Academy's About image extends beyond its hit region.
    for name, condition, width, host_width in (
        ("jk2mp-about", NOT(academy), 320, 300),
        ("jk3mp-about", academy, 500, 360),
    ):
        section(name, AND(condition, multiplayer, pause, about), [
            picture(name + "-box", "menu_box_ingame", 11, 41, width, 240),
            picture(name + "-host", "menu_blendbox", 21, 46, host_width, 20, additive=True),
        ])
    # ingame_join has no menu border. The same four named strips are
    # shared by the team, free-for-all and Power Duel action groups.
    section("arena-join", AND(multiplayer, pause, join), [
        picture("arena-join-box", "menu_box_ingame", 55, 40, 128, 128),
        *(picture(f"arena-join-button{i+1}", "menu_buttonback", 57, 44 + 30*i, 124, 30,
                  additive=True, show=op("==", join_strip, i)) for i in range(4)),
        *(picture(f"arena-join-current{i+1}", "", 58, 49 + 30*i, 2, 20,
                  tint=(.549, .854, 1, 1), show=op("==", join_current, i)) for i in range(4)),
    ])
    section("arena-vote", AND(multiplayer, pause, vote), [
        picture("arena-vote-box", "menu_box_ingame", 431, 41, 80, 68),
        picture("arena-vote-yes", "menu_buttonback", 433, 45, 76, 30, additive=True, show=op("==", vote_focus, 0)),
        picture("arena-vote-no", "menu_buttonback", 433, 75, 76, 30, additive=True, show=op("==", vote_focus, 1)),
    ])

    # ingame_callvote.menu uses the same bordered popup for four groups.
    # The General rows and Game Type cycle use text focus without a glow.
    for ja, condition, name in ((False, NOT(academy), "jk2mp-call"), (True, academy, "jk3mp-call")):
        visible = AND(condition, multiplayer, pause, call_vote)
        layers = [
            picture(name + "-box", "menu_box_ingame", 271, 41, 360, 210),
            picture(name + "-title", "menu_blendbox", 281, 46, 340, 15, additive=True,
                    tint=(.549, .854, 1, 1) if ja else (1, 1, 1, 1)),
        ]
        if ja:
            layers.extend(panel(name + "-panel", 392, 77, 235, 135))
        for i in range(4):
            layers.append(picture(f"{name}-tab-{i}", "menu_blendbox2", 271 if ja else 281,
                                  (76 if ja else 84) + 30 * i, 120 if ja else 103, 30, additive=True,
                                  show=op("==", call_focus, i)))
        done = op("==", call_focus, op("+", 5, op("*", call_tab, 3)))
        layers.append(picture(name + "-done", "menu_buttonback", 411 if ja else 541, 227 if ja else 211,
                              80, 30, additive=True, show=AND(op(">=", call_tab, 1), done)))
        section(name, visible, layers)

        # Map and Kick share the list geometry. Academy's maplist item
        # targets "map" on mouseEnter, so its own border stays orange.
        top, height = (97, 108) if ja else (85, 120)
        border = (1, .682, 0, .8) if ja else (.5, .5, .5, .5)
        hot = op("==", call_focus, 13) if ja else op("==", call_focus, sel(op("==", call_tab, 2), 10, 13))
        layers = listbox(name, 392, top, 230, height, border, hot, (.7, 0, 0, 1), call_row, call_thumb,
                         exited=AND(op("==", call_tab, 3), call_exited))
        section(name + "-list", AND(visible, op(">=", call_tab, 2)), layers)

    # Both ingame_leave.menu popups retain the strip and reuse the same
    # three highlights. Confirmation prompts have no mouseEnter handler.
    for name, condition, left, width in (
        ("jk2mp-leave", NOT(academy), 490, 140),
        ("jk3mp-leave", academy, 474, 156),
    ):
        layers = [picture(name + "-box", "menu_box_ingame", left, 40, width, 100)]
        for row in range(3):
            selection = op("+", row, op("*", op("+", quit_phase, -1), 3))
            show = op("==", quit_focus, selection)
            layers.append(picture(f"{name}-{row}", "menu_buttonback", left + 2, 45 + 30 * row,
                                  width - 4, 30, additive=True,
                                  show=AND(show, op("==", quit_phase, 1)) if row == 0 else show))
        section(name, AND(condition, multiplayer, pause, op(">=", quit_phase, 1)), layers)

    def setup_page(variant, condition, title, tab, volume, apply, defaults, restart):
        # PC ingamesetup.menu and ingame_setup.menu share the row names,
        # but their mouseEnter scripts select different numbered highlights.
        ja = variant.startswith("jk3")
        mp = variant.endswith("mp")
        name = variant + "-setup"
        visible = AND(condition, pause, op(">=", setup, 1))
        layers = []
        if mp:
            layers.append(picture(name + "-box", "menu_box_ingame", 46, 36 if ja else 41, 570 if ja else 550, 335))
        layers.append(picture(name + "-title", "menu_blendbox", *title, additive=True,
                              tint=(.549, .854, 1, 1) if ja else (1, 1, 1, 1)))
        left, top, w, h = tab
        for i in range(5):
            # The campaign leaves an extra slot before Defaults.
            slot = i + 1 if i == 4 and not mp else i
            layers.append(picture(f"{name}-tab-{i}", "menu_blendbox2", left, top + slot * h, w, h,
                                  additive=True, show=AND(NOT(warning), op("==", setup_focus, i))))
        if ja:
            rect = (257, 78, 350, 250) if mp else (261, 186, 340, 225)
            layers.extend(panel(name + "-panel", *rect))
        else:
            layers.append(picture(name + "-panel", "menu_box1", 246 if mp else 300, 82 if mp else 171, 300, 250))
        if variant == "jk3sp":
            layers.append(picture(name + "-back", "menu_buttonback", 59, 444, 130, 24, additive=True,
                                  show=AND(NOT(warning), op("==", setup_focus, 34))))
        section(name, visible, layers)

        if variant == "jk3sp":
            border = (.5, .5, .5, .5)
            mods = listbox(name + "-mods", 270, 196, 320, 176, border, op("==", setup_focus, 64),
                           border, S(doc.number("modRow")), S(doc.number("modThumb")), campaign=True)
            mods.append(picture(name + "-mods-run", "menu_buttonback", 260, 384, 340, 14,
                                additive=True, show=op("==", setup_focus, 65)))
            section(name + "-mods-page", AND(visible, op("==", setup, 8)), mods)

        video = op("==", setup, 1)
        sound = op("==", setup, 3)
        ja_sp = variant == "jk3sp"
        layers = []
        # MouseEnter selects a named strip. The authored rectangle includes
        # gaps, duplicate cvar rows and the smaller language Apply button.
        highlight = name + "-strip"
        layers.append(picture(highlight, "menu_blendbox", 0, 0, 0, 0, additive=True,
                              show=S(doc.boolean("setupStrip"))))
        for axis, key, extent in (("left", "X", 640), ("top", "Y", 480),
                                  ("width", "Width", 640), ("height", "Height", 480)):
            doc.bind(highlight + "." + axis, highlight, axis,
                     op("*", S(doc.number("strip" + key)), 100 / extent))
        if ja_sp:
            layers.append(picture(name + "-vsync", "menu_buttonback", 260, 328, 340, 20, additive=True,
                                  show=AND(video, op("==", setup_focus, 27))))
        layers.append(picture(name + "-apply", "menu_blendbox" if variant == "jk3mp" else "menu_blendbox2",
                              *apply, additive=True, tint=(1, .5, .5, 1),
                              show=AND(video, setup_dirty, op("==", setup_focus, 28))))
        ex, ey = ((343, 237 if ja else 242) if mp else (366, 316) if ja else (381, 331))
        layers.append(picture(name + "-eax", "eax", ex, ey, 128, 64, show=AND(sound, setup_eax)))
        for i, pos in enumerate(volume[1:]):
            state = ("setupEffects", "setupMusic", "setupVoice")[i]
            slider(variant, layers, state, volume[0], pos, op("==", setup_focus, 6 + i), sound)
        section(name + "-settings", visible, layers)

        for page_id, suffix in ((2, "-video2"), (4, "-options")):
            node = name + suffix
            layers = []
            if page_id == 2:
                if ja_sp:
                    # Academy moves the same button glow to each of these
                    # authored positions instead of using numbered strips.
                    for key, pos in ((36, 265), (38, 285), (37, 301), (42, 315),
                                     (43, 329), (39, 343), (40, 359), (41, 392)):
                        hot = op("==", setup_focus, key)
                        layers.append(picture(f"{node}-{key}", "menu_buttonback", 260, pos, 340, 20,
                                              additive=True, show=AND(hot, setup_anisotropy) if key == 40 else hot))
                elif not mp:
                    layers.append(picture(node + "-41", "menu_buttonback", 355, 391, 200, 20,
                                          additive=True, show=op("==", setup_focus, 41)))
                gx, gy, gw, brightness_y = {
                    "jk2sp": (310, 171, 280, 251),
                    "jk3sp": (290, 198, 280, 267),
                    "jk2mp": (266, 102, 260, 182),
                    "jk3mp": (266, 99, 260, 177),
                }[variant]
                layers.append(picture(node + "-test", "greyscale", gx, gy, gw, 36))
                slider(variant, layers, "setupBrightness", volume[0], brightness_y, op("==", setup_focus, 36), None)
                if ja:
                    slider(variant, layers, "setupAnisotropy", 439 if mp else 442, 259 if mp else 359,
                           op("==", setup_focus, 40), None if mp else setup_anisotropy)
            if layers:
                section(node, AND(visible, op("==", setup, page_id)), layers)

        # Defaults and restart overlay the normal panel. Academy SP uses
        # another blue bordered fill instead of the red warning artwork.
        for group_id, key, label, (box, yes, no, y) in ((5, 15, "defaults", defaults), (6, 32, "restart", restart)):
            node = name + "-" + label
            layers = panel(node + "-box", *rect) if ja_sp else [
                picture(node + "-box", "menu_boxred", *box, tint=(1, 1, 1, 1 if ja else .5))
            ]
            layers.extend([
                picture(node + "-yes", "menu_buttonback", yes, y, 120, 32, additive=True, show=op("==", setup_focus, key)),
                picture(node + "-no", "menu_buttonback", no, y, 120, 32, additive=True, show=op("==", setup_focus, key + 1)),
            ])
            section(node, AND(visible, op("==", setup, group_id)), layers)

    jo_warning = ((300, 171, 300, 250), 467, 305, 386)
    setup_page("jk2sp", outcast_sp, (150, 145, 450, 16), (120, 173, 170, 30),
               (433, 191, 211, 231), (120, 383, 170, 30), jo_warning, jo_warning)
    setup_page("jk3sp", academy_sp, (100, 164, 440, 16), (80, 185, 180, 24),
               (442, 188, 216, 244), (260, 384, 340, 14), (None, 466, 276, 356), (None, 467, 305, 386))
    setup_page("jk2mp", AND(multiplayer, NOT(academy)), (66, 46, 510, 28), (66, 84, 170, 30),
               (394, 102, 122), (66, 264, 170, 30), ((246, 82, 300, 250), 393, 266, 282),
               ((266, 82, 300, 250), 413, 286, 282))
    setup_page("jk3mp", AND(multiplayer, academy), (66, 41, 510, 28), (66, 79, 185, 30),
               (394, 97, 117, 137), (306, 301, 200, 18), ((256, 77, 352, 252), 476, 266, 277),
               ((256, 77, 302, 252), 413, 286, 277))

    # Leaving Video with unapplied changes opens a separate popup. Both
    # Outcast menus defer to vid_warning.menu with a one-pixel parent
    # border. Only Academy SP requests ingamevid_warning.menu.
    for name, condition, box, title, apply_x, discard_x, y, height in (
        ("jk2-warning", NOT(academy), (101, 121, 440, 320), (211, 150, 220, 20), 341, 181, 387, 32),
        ("jk3sp-warning", academy_sp, (100, 120, 440, 320), (120, 130, 400, 20), 340, 180, 380, 24),
        ("jk3mp-warning", AND(multiplayer, academy), (100, 100, 440, 320), (120, 129, 400, 20), 340, 180, 386, 24),
    ):
        section(name, AND(pause, warning, condition), [
            picture(name + "-box", "menu_boxred", *box),
            picture(name + "-title", "menu_blendbox", *title, additive=True),
            picture(name + "-apply", "menu_buttonback", apply_x, y, 120, height, additive=True,
                    show=op("==", setup_focus, 32)),
            picture(name + "-discard", "menu_buttonback", discard_x, y, 120, height, additive=True,
                    show=op("==", setup_focus, 33)),
        ])

    page("jk2sp", outcast_sp, [
        picture("jk2sp-resume", "menu_buttonback", 495, 444, 130, 24, additive=True,
                show=AND(op("==", focus, -3), NOT(waiting))),
        picture("jk2sp-box", "menu_box1", 300, 171, 300, 250),
    ], (150, 145, 450, 16), (464, 211, 331))
    page("jk3sp", academy_sp, [
        picture("jk3sp-resume", "menu_buttonback", 455, 444, 130, 24, additive=True,
                show=AND(op("==", focus, -3), NOT(waiting))),
        picture("jk3sp-back", "menu_buttonback", 59, 444, 130, 24, additive=True,
                show=AND(op("==", focus, -4), NOT(waiting))),
        *panel("jk3sp-box", 261, 186, 340, 225),
    ], (100, 164, 440, 16), (442, 230, 300))

    # ui/jk2mp and ui/jamp ingame_controls.menu include the window border.
    # The movement rows activate highlight2 through highlight11.
    page("jk2mp", AND(NOT(academy), multiplayer), [
        picture("jk2mp-popup", "menu_box_ingame", 46, 41, 550, 335),
        picture("jk2mp-box", "menu_box1", 246, 82, 300, 250),
    ], (66, 46, 510, 28), (425, 122, 242))
    page("jk3mp", AND(academy, multiplayer), [
        picture("jk3mp-popup", "menu_box_ingame", 46, 36, 550, 345),
        *panel("jk3mp-box", 257, 78, 320, 280),
    ], (66, 41, 510, 28), (425, 117, 237))
    # rules.menu keeps the title frame behind every description page.
    section("rules-outcast", AND(rules, NOT(academy)), [
        picture("rules-frame", "menu1", 0, 0, 640, 480),
        picture("rules-blue", "menu3", 15, 0, 60, 480, additive=True),
        picture("rules-red", "menu3r", 75, 0, 60, 480, additive=True),
        picture("rules-logo", "menu4", 143, 12, 470, 93),
        halo("rules-sweep", "menu2", -255, -50, 600, sel(topics, .3, .7)),
        halo("rules-sweep-r", "menu2r", -195, 35, 600, sel(topics, .3, .7)),
        logo("rules-emblem", -78, 83, 250),
        logo("rules-emblem-r", -19, 167, 250),
        halo("rules-flare", "menu2b", -155, 50, 400, .3),
        halo("rules-flare-r", "menu2br", -95, 135, 400, .3),
        picture("rules-line", "menu_line", 125, 136, 500, 4),
        picture("rules-title", "menu_blendbox", 150, 145, 450, 16, additive=True),
        picture("rules-detail", "menu_box1", 300, 171, 300, 250, show=topics),
    ])
    section("rules-academy", AND(rules, academy), [
        picture("rules-heading", "menu_buttonback", 150, 162, 340, 20, additive=True, show=NOT(topics)),
        picture("rules-category", "menu_blendbox", 100, 164, 440, 16, additive=True,
                tint=(.549, .854, 1, 1), show=AND(topics, NOT(moves))),
    ])
    section("rules-panel", AND(academy, topics, op("<", rules_page, 5)), panel("rules-box", 226, 184, 370, 230))

    # rules_moves.menu replaces the logo and top row with the stance selector.
    section("rules-moves", AND(academy, moves), [
        picture("moves-header", "menu_blendbox", 100, 5, 440, 24, additive=True, tint=(.549, .854, 1, 1)),
        picture("moves-type-title", None, 25, 47, 255, 23, tint=(0, 0, .6, 1)),
        *panel("moves-type", 25, 69, 255, 30, fill=(0, 0, 0, 0)),
        picture("moves-list-title", None, 26, 110, 253, 23, tint=(0, 0, .6, 1)),
        *panel("moves-list", 26, 131, 253, 250, fill=(0, 0, .5, .25), border=(0, 0, .8, 1)),
        *panel("moves-character", 286, 39, 330, 370, fill=(0, 0, 0, 0)),
    ])

    highlight = state_rect("ruleFocus")
    button = S(doc.boolean("ruleBack"))
    active = op(">", highlight[2], 0)
    elements = [positioned("rules-focus", "menu_blendbox2", highlight, AND(active, NOT(button)), True),
                positioned("rules-button", "menu_buttonback", highlight, AND(active, button), True)]
    for key in ("ruleIcon", "ruleIcon2"):
        bounds = state_rect(key)
        elements.append(positioned(key + "-image", key, bounds, op(">", bounds[2], 0)))
    x, y, w, h = state_rect("ruleView")
    right = op("+", x, op("-", w, 17))
    for image, top, height in (("scrollbar_arrow_up_a", op("+", y, 1), 16),
                               ("scrollbar", op("+", y, 16), sel(op(">", h, 31), op("-", h, 31), 0)),
                               ("scrollbar_arrow_dwn_a", op("+", y, op("-", h, 17)), 16),
                               ("scrollbar_thumb", S(doc.number("ruleThumb")), 16)):
        elements.append(positioned("rules-" + image, image, (right, top, 16, height), op(">", w, 0)))
    section("rules-content", rules, elements)
    driver = S(doc.boolean("driver"))
    for title, condition, left, top, done in (
        ("jk2", NOT(academy), 101, 121, (281, 414, 40, 24)),
        ("jk3", academy, 100, 120, (250, 413, 140, 24)),
    ):
        section(title + "-driver", AND(driver, condition), [
            picture(title + "-driver-box", "menu_boxred", left, top, 440, 320),
            picture(title + "-driver-done", "menu_buttonback", *done, additive=True,
                    show=S(doc.boolean("driverHover"))),
        ])

    # Academy SP keeps plain labels on its first four toolbar buttons.
    labels = _campaign_labels(doc)
    section("strip-shadows", OR(multiplayer, NOT(academy)),
            _campaign_labels(doc, (f"pause{i}" for i in range(4)), shadow=True))
    groups.append(ui.group("control-labels", ui.FULL,
                           _campaign_labels(doc, (f"pause{i}" for i in range(4, 12)), shadow=True) + labels))
    # Keep the animated backgrounds edge to edge. Controls, lettering and
    # the cursor all use the same fitted campaign canvas. Arena uses 100%.
    width = S(doc.number("canvasWidth", 100))
    height = S(doc.number("canvasHeight", 100))
    for layer in groups:
        ident = layer["id"]
        if ident in ("outcast-backdrop", "academy-backdrop"):
            continue
        layer["properties"] = {**layer["properties"], "left": ui.length(0, "%"), "top": ui.length(0, "%")}
        for prop, value in (("left", op("-", 50, op("*", .5, width))), ("width", width),
                            ("top", op("-", 50, op("*", .5, height))), ("height", height)):
            doc.bind(ident + ".canvas." + prop, ident, prop, value)
    doc.on("onInit", *doc.joins)
    return doc.build(ui.group("controls-root", ui.FULL, groups))


def siege_document(objectives=False, briefing=False) -> dict:
    """Academy siege_class.menu backdrop, map and text-scroll viewport."""
    doc = HudDocument("jkx.classic_briefing" if briefing else "jkx.classic_objectives" if objectives else "jkx.classic_siege")
    layers = []

    def layer(key, x, y, w, h, color=None, *, source=None, visible=None):
        props = ui.absolute(ui.length(x * 100 / 640, "%"), ui.length(y * 100 / 480, "%"),
                            ui.length(w * 100 / 640, "%"), ui.length(h * 100 / 480, "%"))
        if color:
            props["background-color"] = ui.colour(list(color))
        else:
            doc.bind(key + ".image", key, "image", S(doc.string(source or key)))
        if visible:
            props["display"] = ui.keyword("none")
            doc.show(key, S(doc.boolean(visible)))
        layers.append(ui.group(key, props) if color else ui.picture(key, "_white", props, fit="fill"))

    white = [1, 1, 1, 1]
    amber = [1, .682, 0, 1]
    cyan = [.549, .854, 1, 1]

    def test(name, value):
        return op("==", S(doc.number(name)), value)

    def choose(condition, yes, no):
        return [sel(condition, a, b) for a, b in zip(yes, no)]

    def box(x, y, w, h):
        return ui.absolute(ui.length(x * 100 / 640, "%"), ui.length(y * 100 / 480, "%"),
                           ui.length(w * 100 / 640, "%"), ui.length(h * 100 / 480, "%"))

    def caption(key, x, y, width, size=1, ink=white, *, left=False, menu=False):
        # The menu face fits between the class scrollbar and the lower footer.
        # All other labels use the arena face and its one-unit drop shadow.
        height = 13 if menu else size * 15
        pixels = op("*", 1.5, S(doc.number(key + "Size", height)))
        for shadow in ((False,) if menu else (True, False)):
            name = key + ("-shadow" if shadow else "-caption")
            offset = int(shadow)
            props = box(x + offset - (0 if left else width / 2), y + offset - height / 2, width, height)
            props.update(ui.typeface("profont" if menu else "lowpixel", 15, height * 1.5, white))
            props.update({"text-align": ui.keyword("left" if left else "center"),
                          "white-space": ui.keyword("nowrap"), "overflow": ui.keyword("hidden"),
                          "text-overflow": ui.keyword("ellipsis")})
            doc.bind(name + ".size", name, "font-size", pixels)
            doc.bind(name + ".text", name, "text", S(doc.string(key)))
            if shadow:
                props["color"] = ui.colour([.15, .15, .15, 1])
            elif ink != white:
                doc.bind(name + ".ink", name, "color", list(ink))
            layers.append(ui.label(name, "#str_230007", props))

    def heading(key, x, y, width, height, align, ink):
        # Item_SetTextExtents uses textalignx as the anchor and textaligny
        # as the top. These titles have the normal, unshadowed text style.
        name = key + "-caption"
        origin = x - {"left": 0, "center": width / 2, "right": width}[align]
        props = box(origin, y, width, height)
        props.update(ui.typeface("lowpixel", 1.5 * height, 1.5 * height, ink))
        props.update({"text-align": ui.keyword(align), "white-space": ui.keyword("nowrap"),
                      "overflow": ui.keyword("hidden"), "text-overflow": ui.keyword("ellipsis")})
        doc.bind(name + ".size", name, "font-size", op("*", 1.5, S(doc.number(key + "Size", height))))
        doc.bind(name + ".text", name, "text", S(doc.string(key)))
        layers.append(ui.label(name, "#str_230007", props))

    def art(key, bounds, *, source=None, bright=None, marker=False, material=None):
        props = {**box(*bounds), "display": ui.keyword("none")}
        if marker:
            # Script_SetItemRectCvar offsets the authored rect by the parent origin.
            for prop, field, extent, origin in (("left", "X", 640, 15), ("top", "Y", 480, 40),
                                                ("width", "W", 640, 0), ("height", "H", 480, 0)):
                value = S(doc.number(key + field))
                if briefing and origin:
                    value = op("+", value, origin)
                doc.bind(key + "." + prop, key, prop, op("*", value, 100 / extent))
        if not material:
            image = S(doc.string(source or key))
            doc.bind(key + ".image", key, "image", image)
            doc.show(key, op("!=", image, ""))
        else:
            del props["display"]
        if bright is not None:
            props["image-color"] = ui.colour(white)
            doc.bind(key + ".light", key, "image-color", choose(bright, white, [.5, .5, .5, 1]))
        layers.append(ui.picture(key, material or "_white", props, fit="fill"))

    def completed(key, bounds, done):
        # Two three-pixel diagonals on Raven's 32-unit canvas. Keep their
        # widths proportional to the tile when the menu stretches.
        outline = ((1, 3.5), (3, 1.5), (15.5, 14), (28.5, 1), (31, 3.5), (18, 16.5),
                   (30.5, 29), (28.5, 31), (15.5, 18.5), (3, 31), (1, 29), (13.5, 16.5))
        points = [({"fraction": x / 32}, {"fraction": y / 32}) for x, y in outline]
        props = {**box(*bounds), "display": ui.keyword("none")}
        doc.show(key, S(doc.boolean(done)))
        layers.append(ui.vector(key, props, [ui.path("cross", points, fill=ui.solid(white))]))

    def description(prefix, left, y, width):
        for row in range(5):
            caption(f"{prefix}{row}", left, y + row * 15, width, .95, left=True)

    if briefing:
        # ingame_siegeobjectives.menu coordinates are relative to (15, 40).
        blue = (.2, .3, .7, 1)
        gold = (.79, .64, .22, 1)
        layer("backdrop", 15, 40, 610, 425)
        layer("mappic", 435, 82, 180, 348, visible="hasMap")
        layer("objectivetitle", 135, 45, 390, 28, source="blend")
        for key, y in (("primaryobj", 82), ("secondaryobj", 190)):
            layer(key + "-border", 25, y, 200, 24, gold)
            layer(key, 26, y + 1, 198, 22, blue)
        for i in range(7):
            key = f"secondary{i + 1}"
            layer(key + "-border", 230 + i * 29, 190, 24, 24, gold, visible=key)
            layer(key + "-button", 231 + i * 29, 191, 22, 22, blue, visible=key)
        for i, x in enumerate((25, 227)):
            layer(f"pic{i}-frame", x, 294, 192, 128, gold, visible=f"pic{i}")
        heading("objectives", 330, 47, 390, 15.3, "center", white)
        for i, x in enumerate((25, 227)):
            heading(f"briefTitle{i}", 31, 81 + i * 108, 194, 16, "left", white)
            description(f"brief{i}_", 25, 108 + i * 108, 402)
            art(f"photo{i}", (x + 1, 295, 190, 126))
            caption(f"caption{i}", x + 96, 429, 192, .8, gold)
            art(f"pin{i}", (0, 0, 0, 0), marker=True)
        for i in range(1, 8):
            highlighted = OR(test("briefHover", i), test("briefSelected", i))
            caption(f"secondaryLabel{i}", 242 + (i - 1) * 29, 202, 22, 1.1, choose(highlighted, gold, white))
        caption("accept", 325, 445, 295, 1.2, choose(test("briefHover", -1), white, gold))
        return doc.build(ui.group("briefing-root", ui.FULL, layers))

    if not objectives:
        layer("base", 0, 0, 640, 480, (.05, .07, .09, 1))
    layer("backdrop", 0, 0, 640, 480)
    layer("mappic", 70, 46, 180, 320, visible="hasMap")
    title = (.05, .13, .25, 1)
    layer("objectivetitle", 7, 7, 308, 20, title)
    layer("obj_minidesc", 7, 378, 308, 20, title)
    if objectives:
        # ingame_objectives.menu has a full backdrop but only a 322-unit interactive panel.
        for top, height in ((5, 370), (378, 98)):
            for edge, rect in enumerate(((5, top, 310, 1), (5, top + height - 1, 310, 1),
                                         (5, top, 1, height), (314, top, 1, height))):
                layer(f"border-{top}-{edge}", *rect, (1, 1, 1, 1))
    heading("objectives", 167, 6, 296, 15.3, "center", amber)
    heading("goalTitle", 307, 378, 300, 14, "right", amber)
    for side, x in ((1, 22), (2, 273)):
        prefix = f"team{side}_"
        art(prefix + "icon", (x - 9, 60, 45, 45))
        for n in range(1, 9):
            goal = f"{prefix}obj{n}_"
            y = 120 + 30 * (n - 1)
            active = AND(test("goalSide", side), test("goalNumber", n))
            over = test(prefix + "hover", n)
            strength = sel(OR(active, over), 1, .7)
            key = goal + "tile"
            props = {**box(x, y, 24, 24), "display": ui.keyword("none"), "background-color": ui.colour(white)}
            doc.show(key, S(doc.boolean(goal + "exists")))
            doc.bind(key + ".color", key, "background-color",
                     [strength, 0, 0, 1] if side == 1 else [0, 0, strength, 1])
            layers.append(ui.group(key, props, []))
            tint = choose(over, white, choose(active, amber, [.75, .75, .75, 1]))
            caption(goal + "label", x + 12, y + 12, 23, 1.4, tint)
            completed(goal + "cross", (x, y, 24, 24), goal + "done")
    for n in range(1, 9):
        art(f"pin{n}", (0, 0, 0, 0), marker=True)
    description("goalLine", 10, 401, 190)
    art("goalPhoto", (208, 398, 107, 78))
    if objectives:
        caption("complete", 262, 436, 106, .9)
        caption("accept", 155, 467, 150, ink=choose(S(doc.boolean("acceptHover")), white, amber))
        return doc.build(ui.group("objectives-root", ui.FULL, layers))
    layer("joinateam", 318, 27, 316, 20, title)
    layer("siegeclassconfigtitle", 318, 130, 316, 20, title)
    # Item_SetScreenCoords adds the one-unit item border. Each list has a
    # separate horizontal scroll range and a 34-unit image cell.
    def outline(key, x, y, w, h, visible=None):
        props = ui.absolute(ui.length(x * 100 / 640, "%"), ui.length(y * 100 / 480, "%"),
                            ui.length(w * 100 / 640, "%"), ui.length(h * 100 / 480, "%"))
        props.update({"border-width": ui.length(1), "box-sizing": ui.keyword("border-box"),
                      "border-color": ui.colour([1, 1, 1, 1])})
        if visible:
            props["display"] = ui.keyword("none")
            doc.show(key, S(doc.boolean(visible)))
        layers.append(ui.group(key, props, []))

    for row, (x, y, width, count) in enumerate(((327, 247, 148, 4), (480, 247, 148, 4), (321, 300, 311, 9))):
        feed = f"feed{row}"
        outline(feed, x, y, width, 52)
        for column in range(count):
            key = f"{feed}_{column}"
            left = x + 34 * column
            layer(key, left + 2, y + 2, 32, 32, visible=key + "_visible")
            outline(key + "-border", left + 1, y + 1, 33, 33, key + "_selected")
        for part, source, left, size in (("left", "scrollbar_arrow_left", x + 1, 16),
                                          ("track", "scrollbar", x + 16, width - 31),
                                          ("right", "scrollbar_arrow_right", x + width - 17, 16),
                                          ("thumb", "scrollbar_thumb", x + 17, 16)):
            layer(feed + "-" + part, left, y + 35, size, 16, source=source, visible=feed + "_bar")
        doc.bind(feed + ".thumb", feed + "-thumb", "left", op("*", S(doc.number(feed + "_thumb")), 100 / 640))

    frame = layers
    layers = []
    layer("scrollbar_arrow_up_a", 610, 357, 16, 16)
    layer("scrollbar", 610, 372, 16, 54)
    layer("scrollbar_arrow_dwn_a", 610, 424, 16, 16)
    layer("scrollbar_thumb", 610, 373, 16, 16)
    doc.bind("thumb.top", "scrollbar_thumb", "top", op("*", S(doc.number("thumb", 373)), 100 / 480))
    doc.show("description-bar", S(doc.boolean("description")))
    frame.append(ui.group("description-bar", {**ui.FULL, "display": ui.keyword("none")}, layers))
    layers = frame
    heading("joinTitle", 324, 29, 300, 11.9, "left", amber)
    heading("classTitle", 324, 132, 300, 11.9, "left", amber)
    for i, material in enumerate(("mp_spec_symbol", "mp_autoteam_symbol")):
        focused = S(doc.boolean(f"action{i}Focus"))
        art(f"action{i}Icon", (556, 45 + 40 * i, 32, 32), material="q4-decl/jk3/hud/" + material, bright=focused)
        caption(f"action{i}", 572, 81 + 40 * i, 112, .85, choose(focused, amber, [.8, .48, 0, 1]))
        side = i + 1
        selected = test("side", side)
        hover = test("sideHover", side)
        art(f"side{side}", (355 + i * 100, 66 + i, 45, 45), source=f"team{side}_icon", bright=OR(selected, hover))
        caption(f"team{side}_name", 377 + i * 100, 55, 96, .98, choose(hover, white, choose(selected, amber, cyan)))
    for i in range(6):
        x = 328 + i * 51
        selected = test("selectedClass", i)
        available = S(doc.boolean(f"class{i}Enabled"))
        caption(f"class{i}", x + 22, 156, 49, .85,
                choose(available, choose(selected, amber, cyan), [.43, .47, .54, 1]))
        art(f"portrait{i}", (x, 165, 45, 45), bright=OR(selected, test("classHover", i)))
        doc.bind(f"portrait{i}.top", f"portrait{i}", "top", op("*", sel(selected, 162, 165), 100 / 480))
        caption(f"count{i}", x + 22, 216, 44)
    for i in range(3):
        caption(f"stat{i}", 377 + 104 * i, 240, 100, ink=cyan)
    for i in range(9):
        caption(f"rank{i}", 620 if i == 8 else 350 + 34 * i, 327, 10, .5, left=True, menu=True)
    for i in range(6):
        caption(f"description{i}", 332, 363.5 + 13 * i, 274, left=True, menu=True)
    caption("feedHint", 480, 450.5, 312, ink=[1, .682, 0, .8], menu=True)
    caption("cancel", 400, 467, 145, 1.1, choose(test("footer", 1), white, amber))
    caption("accept", 555, 467, 145, 1.1,
            choose(S(doc.boolean("acceptEnabled")), choose(test("footer", 2), white, amber), [.43, .47, .54, 1]))
    return doc.build(ui.group("siege-root", ui.FULL, layers))
