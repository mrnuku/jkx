# Copyright (C) 2026 JKX
"""Classic player setup, campaign appearance and arena configuration."""
from __future__ import annotations

import math

import build_retained_screens as ui
from remastered_hud_base import HudDocument, S, op


def _rect(x, y, w, h):
    return ui.absolute(*(ui.length(value * 100 / extent, "%") for value, extent in
                         zip((x, y, w, h), (640, 480, 640, 480))))


def _shown(doc, key, props, condition):
    doc.show(key, condition)
    return {**props, "display": ui.keyword("none")}


def _setup_scrollbar(doc, role, title, bounds, vertical=False):
    from scrollbar import ARROWS, menu_paths

    # FEEDER_Q3HEADS shifts the vertical rail two pixels left of its hit area.
    left, top, width, height = bounds
    x = left + width - 19 if vertical else left
    y = top if vertical else top + height - 17
    extent = height if vertical else width
    bank = "saber_menu" if title == "jk3" else "player_setup"
    start, stop = ARROWS[:2] if vertical else ARROWS[2:]
    parts = []
    for leaf, offset, size in ((start, 1, 16), ("scrollbar", 16, extent - 31),
                               (stop, extent - 17, 16), ("scrollbar_thumb", 0, 16)):
        node = role + "-" + leaf
        props = _rect(x, y + offset, 16, size) if vertical else _rect(x + offset, y, size, 16)
        if leaf == "scrollbar_thumb":
            prop, base, span = ("top", y, 480) if vertical else ("left", x, 640)
            thumb = S(doc.number(role + "_thumb"))
            doc.bind(node + "." + prop, node, prop, op("*", op("+", base, thumb), 100 / span))
            parts.append(ui.picture(node, f"q4-decl/{title}/{bank}/{leaf}", props, fit="fill"))
        else:
            parts.append(ui.vector(node, props, menu_paths(title, bank, leaf)))
    return ui.group(role, _shown(doc, role, ui.FULL, S(doc.boolean(role + "_visible"))), parts)


def _player_list(doc, role, bounds, size, columns, rows=1):
    # Item_ListBox_Paint puts each image one unit inside the selection.
    # A missing portrait must not shift subsequent cells.
    x, y, w, h = bounds
    heads = role in ("heads2", "heads3")
    base = ([1, .682, 0, 1] if role == "heads3" else [.5, .5, .5, 1]) if heads else [.66, .66, 1, 1]
    focused = S(doc.boolean(role + "_focused"))
    ink = [op("select", focused, hot, cold) for hot, cold in zip([1, 0, 0, 1], base)]
    count, selected = S(doc.number(role + "_count")), S(doc.number(role + "_selected", -1))
    parts = []

    def fill(key, bounds, color, condition=None):
        props = {**_rect(*bounds), "background-color": ui.colour(base)}
        doc.bind(key + ".ink", key, "background-color", color)
        parts.append(ui.group(key, props if condition is None else _shown(doc, key, props, condition)))

    def border(key, color):
        for i, box in enumerate(((x, y, w, 1), (x, y+h-1, w, 1), (x, y+1, 1, h-2), (x+w-1, y+1, 1, h-2))):
            fill(key + str(i), box, color)

    if heads:
        border(role + "-frame", ink)
        fill(role + "-back", (x+1, y+1, w-2, h-2), [0, 0, 0, 1])
    else:
        fill(role + "-back", bounds, [.66, .66, 1, .25])
        border(role + "-frame", base)
    for i in range(columns * rows):
        key = f"{role}-cell{i}"
        a, b = x + (i % columns)*size, y + (i // columns)*size
        occupied = op(">", count, i)
        fill(key + "-selection", (a+1, b+1, size-1, size-1), ink, op("&&", occupied, op("==", selected, i)))
        box = (a+2, b+2, size-2, size-2)
        source = S(doc.string(f"{role}_icon{i}"))
        props = _shown(doc, key, _rect(*box), op("&&", occupied, op("!=", source, "")))
        if role == "tint":
            fill(key + "-white", box, [1]*4, op("&&", occupied, S(doc.boolean(f"tint_white{i}"))))
        elif not heads:
            props["image-color"] = ui.colour([1]*4)
            doc.bind(key + ".tint", key, "image-color", [S(doc.number(f"partTint{c}", 1)) for c in range(3)] + [1])
        doc.bind(key + ".image", key, "image", source)
        parts.append(ui.picture(key, "", props, fit="fill"))
    key = role + "-list"
    return ui.group(key, _shown(doc, key, ui.FULL, S(doc.boolean(role + "_visible"))), parts)


def _setup_page(doc, page, foreground=False):
    from bands import _paths
    layers = []
    name = page + ("-front" if foreground else "-back")

    def picture(item, box, tinted=False):
        key = name + "-" + item
        source = S(doc.string("art." + item))
        props = _shown(doc, key, _rect(*box), op("!=", source, ""))
        doc.bind(key + ".art", key, "image", source)
        if tinted:
            props["image-color"] = ui.colour([1]*4)
            doc.bind(key + ".ink", key, "image-color", [S(doc.number(f"ink.{item}.{c}", 1)) for c in range(4)])
        layers.append(ui.picture(key, "", props, fit="fill"))

    def panel(index, box, outline=False):
        item = "background" + (f"_{index}" if index > 1 else "")
        key = name + "-" + item
        ink = ui.colour([.298, .305, .690, 1])
        props = _shown(doc, key, _rect(*box), S(doc.boolean("show." + item)))
        if outline:
            props.update({"box-sizing": ui.keyword("border-box"), "border-color": ink, "border-width": ui.length(3)})
        else:
            props["background-color"] = ink
        layers.append(ui.group(key, props))

    # PC playerconfig, player_custom and character itemDef order. Control
    # hit tests continue using the same virtual rectangles from the import.
    if page == "outcast":
        picture("background_pic", (106, 41, 430, 425))
        picture("playerconfigtitle", (126, 46, 390, 28))
        layers.append(_player_list(doc, "heads2", (127, 142, 388, 82), 64, 6))
        for item in ("effectfield", "effectfield2"):
            picture(item, (126, 261, 388, 40), True)
        picture("stunbatonicon", (126, 241, 60, 60))
        picture("forcetitlebk", (126, 311, 400, 20))
        picture("configforcebuttonback", (331, 351, 195, 32))
        for i in range(2, 5):
            picture(f"forcetitlebk_{i}", (126, 311, 400, 20))
    elif page == "academy":
        picture("background_pic", (21, 26, 600, 440))
        panel(1, (21, 446, 600, 20))
        picture("playerconfigtitle_glow", (41, 29, 560, 30))
        picture("nameglow", (46, 57, 300, 24))
        panel(2, (38, 93, 570, 230), True)
        panel(3, (38, 83, 570, 20))
        layers.append(_player_list(doc, "heads3", (42, 117, 404, 194), 64, 6, 3))
        picture("custom", (486, 186, 75, 75), True)
        panel(4, (38, 327, 410, 100), True)
        panel(5, (38, 326, 410, 18))
        panel(6, (453, 327, 155, 100), True)
        panel(7, (453, 326, 155, 18))
        picture("saber", (486, 348, 75, 75), True)
        picture("configforcebutton", (296, 346, 75, 75), True)
    elif not foreground and page == "custom":
        picture("background_pic", (106, 41, 430, 425))
        picture("playerconfigtitle", (141, 46, 360, 28))
    elif not foreground:
        picture("really_background", (156, 154, 320, 240))
        picture("background_text", (0, 0, 160, 480))
        picture("background_text_b", (480, 0, 160, 480))
        picture("background", (0, 0, 640, 480))
        for side, x in (("left", 0), ("right", 320)):
            key = name + "-" + side
            props = _shown(doc, key, _rect(x, -60, 320, 160), S(doc.boolean(f"show.{side}_frame")))
            layers.append(ui.vector(key, props, _paths("menu_boxes_" + side)))
        picture("creation_title", (100, 54, 440, 16))
    elif page == "campaign":
        picture("background2", (320, 360, 320, 120))
        picture("speciesbut_glow", (176, 92, 150, 16))
    else:
        picture("speciesbut_glow", (267, 93, 150, 16))
    if page in ("outcast", "academy"):
        x, y = (111, 411) if page == "outcast" else (26, 438)
        for i, team in enumerate(("join", "red", "blue", "spectate")):
            picture("apply" + team + "Button", (x + 105*i, y, 105, 32))
    if foreground:
        campaign = page == "campaign"
        for item, x in zip(("head", "torso", "legs"), (30, 126, 224) if campaign else (121, 217, 315)):
            picture(item + "but_glow", (x, 280 if campaign else 225, 90, 16))
        if campaign:
            picture("backbutton_glow", (59, 444, 130, 24))
            picture("next_glow", (455, 444, 130, 24))
        else:
            picture("backButton", (136, 411, 110, 32))
            picture("applyjoinButton", (396, 411, 110, 32))
    active = op("==", S(doc.string("profile")), page)
    return ui.group(name, _shown(doc, name, ui.FULL, op("&&", active, op("==", S(doc.boolean("foreground")), foreground))), layers)


def player_setup_document() -> dict:
    doc = HudDocument("jkx.player_setup")
    layers = [_setup_page(doc, page) for page in ("outcast", "academy", "custom", "campaign")]
    layers.extend(_setup_page(doc, page, True) for page in ("custom", "campaign"))
    layers.append(_setup_scrollbar(doc, "heads2", "jk2", (127, 142, 388, 82)))
    layers.append(_setup_scrollbar(doc, "heads3", "jk3", (42, 117, 404, 194), vertical=True))
    for role in ("head", "torso", "lower", "tint"):
        tint = role == "tint"
        bounds = (0, 0, 292, 48 if tint else 93)
        key = role + "-feeder"
        props = _rect(0, 0, 640, 480)
        sp = op("==", S("profile"), "campaign")
        doc.bind(key + ".x", key, "left", op("*", op("select", sp, 31, 122), 100/640))
        doc.bind(key + ".y", key, "top", op("*", op("select", sp, 169 if tint else 307, 146 if tint else 248), 100/480))
        items = _player_list(doc, role, bounds, 32 if tint else 72, 9 if tint else 4)
        layers.append(ui.group(key, props, [items, _setup_scrollbar(doc, role, "jk3", bounds)]))
    from jkx_controls import _campaign_labels
    roles = [f"{key}{index}" for index in range(45) for key in ("item", "second")]
    roles.extend(("fieldLabel", "fieldValue", "caret", "help"))
    layers.extend(_campaign_labels(doc, roles))
    return doc.build(ui.group("setup-root", ui.FULL, layers))


def panel_material(academy, leaf):
    # Retain ui.shader's four scrolling stages as well as the additive base.
    return op("select", academy, "q4-decl/jk3/hud/player/" + leaf, "q4-decl/jk2/hud/player/" + leaf)


def arena_popup_document() -> dict:
    """ingame_addbot and ingame_voicechat artwork in original 640 by 480 coordinates."""
    doc = HudDocument("jkx.arena_popup")
    layers = []
    academy = S(doc.boolean("academy"))
    for key, source, x, y, width, height in (
        ("bot", "panel", 106, 41, 240, 128),
        ("okButton", "accent", 126, 135, 200, 30),
        ("voice", "panel", 10, 100, 180, 260),
    ):
        props = ui.absolute(ui.length(x * 100 / 640, "%"), ui.length(y * 100 / 480, "%"),
                            ui.length(width * 100 / 640, "%"), ui.length(height * 100 / 480, "%"))
        props["display"] = ui.keyword("none")
        doc.show(key, S(doc.boolean(key)))
        image = panel_material(academy, "menu_buttonback") if key == "okButton" else S(doc.string(source))
        doc.bind(key + ".image", key, "image", image)
        layers.append(ui.picture(key, "_white", props, fit="fill"))
    props = ui.absolute(ui.length(10 * 100 / 640, "%"), ui.length(105 * 100 / 480, "%"),
                        ui.length(180 * 100 / 640, "%"), ui.length(26 * 100 / 480, "%"))
    props["display"] = ui.keyword("none")
    doc.show("voiceTitle", S(doc.boolean("voice")))
    doc.bind("voiceTitle.height", "voiceTitle", "height",
             op("select", S(doc.boolean("voiceGroup")), 48 * 100 / 480, 26 * 100 / 480))
    layers.append(ui.picture("voiceTitle", "q4-decl/jk3/hud/player/menu_blendbox", props, fit="fill"))
    layers.extend(_popup_labels(doc, academy))
    return doc.build(ui.group("popup-root", ui.FULL, layers))


def _popup_labels(doc, academy):
    from remastered_hud_base import sel, u

    selected = S(doc.number("selection"))
    pulse = S(doc.number("pulse", 1))
    gold = [1, .682, 0, 1]
    blue = [.549, .854, 1, 1]
    layers = []

    def caption(key, x, y, width, align, tint, active=None, visible=True):
        text = S(doc.string(key))
        size = op("*", u(1), S(doc.number(key + ".size", 18)))
        ink = [sel(active, pulse, c) for c in tint] if active is not None else tint
        for shadow in (True, False):
            name = key + ("-shadow" if shadow else "-caption")
            props = {**ui.typeface("lowpixel", 27, 27, [1, 1, 1, 1]),
                     **ui.absolute(ui.length(0, "%"), 0, ui.length(0, "%"), 0),
                     "text-align": ui.keyword(align), "white-space": ui.keyword("nowrap"),
                     "display": ui.keyword("none"), "pointer-events": ui.keyword("none")}
            doc.show(name, visible)
            doc.bind(name + ".text", name, "text", text)
            doc.bind(name + ".color", name, "color", [.15, .15, .15, ink[3]] if shadow else ink)
            doc.bind(name + ".x", name, "left", op("*", op("+", x, int(shadow)), 100 / 640))
            doc.bind(name + ".w", name, "width", op("*", width, 100 / 640))
            doc.bind(name + ".y", name, "top",
                     op("-", op("*", u(1), op("+", y, int(shadow))), op("*", .5, size)))
            for prop in ("font-size", "line-height", "height"):
                doc.bind(name + "." + prop, name, prop, size)
            layers.append(ui.label(name, "#str_230007", props))

    def panel(key):
        name = key + "-labels"
        doc.show(name, S(key))
        return ui.group(name, {**ui.FULL, "display": ui.keyword("none")}, layers)

    category = S("voiceGroup")
    count = S(doc.number("voiceCount"))
    caption("voiceHeading", 12, 117, 176, "center", blue)
    caption("voiceCategory", 12, 137, 176, "center", blue, visible=category)
    for i in range(6):
        caption(f"voiceCommand{i}", 24, sel(category, 167 + i * 30, 153 + i * 30), 156,
                "left", gold, op("==", selected, i), op(">", count, i))
    caption("voiceCancel", 22, 343, 156, "center", gold, op("==", selected, count))
    voice = panel("voice")

    layers = []
    end = sel(academy, 188, 168)
    teams = S(doc.boolean("teams"))
    for i, (label, choice) in enumerate((("nameLabel", "botName"), ("teamLabel", "botTeam"),
                                         ("skillLabel", "botSkill"))):
        tint = [sel(academy, c, 1) for c in gold]
        if i == 1:
            tint = [sel(teams, c, muted) for c, muted in zip(tint, [.5, .5, .5, 1])]
        hot = op("==", selected, i)
        caption(label, 108, 60 + i * 30, op("-", end, 108), "right", tint, hot)
        left = op("+", end, sel(op("!=", S(label), ""), 8, 0))
        caption(choice, left, 60 + i * 30, op("-", 344, left), "left", tint, hot)
    ok = [sel(academy, a, b) for a, b in zip(gold, [.65, .65, 1, 1])]
    caption("botAccept", 126, 151, sel(academy, 160, 200), "center", ok, op("==", selected, 3))
    return voice, panel("bot")


def _force_cost(doc, key, unit, x, y):
    """UI_DrawForceStars uses a 16-unit square and four units of horizontal padding."""
    from remastered_hud_base import sel, u

    # The retail 32px sources leave a wider gutter below and to the right.
    # Keep the rim, optional disc and live cost centred on that same point.
    def circle(radius):
        return [(u(7.25 + radius * math.cos(a * math.pi / 12)),
                 u(7.25 + radius * math.sin(a * math.pi / 12))) for a in range(24)]

    rect = ui.absolute(0, 0, u(16), u(16))
    rim = ui.path("rim", circle(6.25), stroke=ui.stroke(ui.solid([.86, .86, .86, 1]), u(1.25)), blend="additive")
    disc = ui.path("disc", circle(5.15), fill=ui.solid([1, 1, 1, 1]), blend="additive")
    filled = S(doc.boolean(key + "_filled"))
    cost = S(doc.string(key + "_cost"))
    free = op("==", cost, "0")
    doc.show(key + "-disc", filled)
    doc.bind(key + ".fill", key + "-disc", "opacity", sel(free, .75, 1))
    doc.bind(key + ".cost", key + "-digit", "text", cost)
    ink = sel(filled, sel(free, .18, .35), 1)
    doc.bind(key + ".ink", key + "-digit", "color", [ink, ink, ink, 1])
    digit = {**ui.absolute(0, 0, u(14.5), u(14.5)), **ui.typeface("lowpixel", u(10), u(14.5), [1, 1, 1, 1]),
             "text-align": ui.keyword("center"), "white-space": ui.keyword("nowrap")}
    props = {**ui.absolute(ui.length(0, "%"), ui.length(y * 100 / 480, "%"),
                           ui.length(0, "%"), ui.length(16 * 100 / 480, "%")),
             "display": ui.keyword("none"), "opacity": ui.number(1)}
    doc.show(key, S(doc.boolean(key)))
    doc.bind(key + ".left", key, "left", op("+", 50, op("*", unit, (x - 320) * 100 / 640)))
    doc.bind(key + ".width", key, "width", op("*", unit, 16 * 100 / 640))
    doc.bind(key + ".tint", key, "opacity", S(doc.number(key + "_tint", 1)))
    return ui.group(key, props, [
        ui.vector(key + "-rim", rect, [rim]),
        ui.vector(key + "-disc", {**rect, "display": ui.keyword("none"), "opacity": ui.number(1)}, [disc]),
        ui.label(key + "-digit", "#str_230007", digit),
    ])


def force_allocation_document() -> dict:
    """Retained ingame_playerforce panel and the three ownerdraw ranks on each visible row."""
    from jkx_controls import _campaign_labels

    doc = HudDocument("jkx.force_allocation")
    layers = []
    unit = S(doc.number("unit", 1))

    academy = S(doc.boolean("academy"))
    active = S(doc.boolean("templates"))
    button = panel_material(academy, "menu_buttonback")

    def layer(key, x, y, width, height, image, *, hidden=True, visible=None):
        props = ui.absolute(ui.length(0, "%"), ui.length(y * 100 / 480, "%"),
                            ui.length(0, "%"), ui.length(height * 100 / 480, "%"))
        props["image-color"] = ui.colour([1, 1, 1, 1])
        if hidden:
            props["display"] = ui.keyword("none")
            doc.show(key, S(doc.boolean(key)) if visible is None else visible)
        doc.bind(key + ".left", key, "left", op("+", 50, op("*", unit, (x - 320) * 100 / 640)))
        doc.bind(key + ".width", key, "width", op("*", unit, width * 100 / 640))
        doc.bind(key + ".image", key, "image", image if isinstance(image, dict) else S(doc.string(image)))
        layers.append(ui.picture(key, "_white", props, fit="fill"))

    layer("panel", 105, 40, 430, 425, "backdrop", hidden=False)
    layer("playerconfigtitle", 125, 45, 390, 28, panel_material(academy, "menu_blendbox"), hidden=False)
    dark = S(doc.boolean("darkSide"))
    side = op("select", dark, panel_material(academy, "menu_blendboxr"), panel_material(academy, "menu_blendbox"))
    layer("academySide", 105, 125, 225, 20, side, visible=op("&&", active, academy))
    layer("outcastSide", 125, 125, 400, 20, side, visible=op("&&", active, op("!", academy)))
    layer("applyjoinbutton", 245, 410, 150, 32, button)
    layer("canceljoinbutton", 121, 410, 118, 32, button)
    # ingame_playerforce.menu uses the same feeder at two different offsets.
    # Preserve the title-specific field and Save button instead of scaling
    # their hit boxes independently from the bitmap text.
    first = op("select", academy, 121, 125)
    selected = S(doc.number("selection", -1))
    thumb = S(doc.number("thumb", 17))

    def cell(key, x, y, width, height, image=None, tint=(1, 1, 1, 1), additive=False, visible=active):
        props = ui.absolute(ui.length(0, "%"), ui.length(0, "%"), ui.length(0, "%"), ui.length(height*100/480, "%"))
        props["display"] = ui.keyword("none")
        props["image-color" if image else "background-color"] = ui.colour(list(tint))
        if additive:
            props["image-blend"] = ui.keyword("additive")
        doc.show(key, visible)
        doc.bind(key + ".left", key, "left", op("+", 50, op("*", unit, op("*", op("-", op("+", first, x), 320), 100/640))))
        doc.bind(key + ".top", key, "top", op("*", y, 100/480))
        doc.bind(key + ".width", key, "width", op("*", unit, width*100/640))
        if image:
            doc.bind(key + ".image", key, "image", image if isinstance(image, dict) else S(doc.string(image)))
            layers.append(ui.picture(key, "_white", props, fit="fill"))
        else:
            layers.append(ui.group(key, props))

    cell("fcflist", 0, 170, 185, 110, tint=(0, 0, .5, .25))
    hover = S(doc.boolean("templateHover"))
    for edge, x, y, w, h in (("top", 0, 170, 185, 1), ("bottom", 0, 279, 185, 1),
                             ("left", 0, 171, 1, 108), ("right", 184, 171, 1, 108)):
        cell("fcf-" + edge, x, y, w, h, tint=(.5, .5, .5, 1))
        doc.bind("fcf-" + edge + ".tint", "fcf-" + edge, "background-color",
                 [op("select", hover, value, .5) for value in (1, 0, 0)] + [1])
    cell("fcf-up", 168, 171, 16, 16, "scrollbar_arrow_up_a")
    cell("fcf-track", 168, 186, 16, 79, "scrollbar", additive=True)
    cell("fcf-down", 168, 263, 16, 16, "scrollbar_arrow_dwn_a")
    cell("fcf-thumb", 168, op("+", 170, thumb), 16, 16, "scrollbar_thumb", additive=True)
    cell("fcf-selected", 3, op("+", 173, op("*", selected, 17)), 165, 17, tint=(.25, .464, .578, .5),
         visible=op("&&", active, op("&&", op(">=", selected, 0), op("<", selected, 6))))
    cell("templatesavebutton", 0, op("select", academy, 320, 340), 185, 32, button,
         visible=op("&&", active, S(doc.boolean("saveFocus"))))
    for row, y in enumerate((170, 187, 204, 221, 238, 263, 280, 297, 314, 331, 356, 373, 390)):
        for step in range(3):
            layers.append(_force_cost(doc, f"rank_{row}_{step}", unit, 450 + step * 20, y))
    roles = ["title", "jedi", "disabled", "hint", "saberA", "saberB", "mastery", "points", "side",
             "templates", "rank", "level0", "level1", "level2", "fieldLabel", "fieldValue", "caret",
             "save", "feedback", "apply", "cancel"]
    roles.extend(f"power{i}" for i in range(13))
    roles.extend(f"preset{i}" for i in range(6))
    layers.extend(_campaign_labels(doc, roles))
    return doc.build(ui.group("force-root", ui.FULL, layers))
