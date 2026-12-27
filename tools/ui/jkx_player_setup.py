"""Outcast and Academy multiplayer setup artwork beneath the JK bitmap text and pointer."""
from __future__ import annotations

import build_retained_screens as ui
from remastered_hud_base import HudDocument, S, op


def player_setup_document() -> dict:
    doc = HudDocument("jkx.player_setup")
    layers = []
    for index in range(64):
        name = f"layer{index}"
        props = {"position": ui.keyword("absolute"), "display": ui.keyword("none"),
                 "image-color": ui.colour([1, 1, 1, 1])}
        doc.show(name, S(doc.boolean(name + "_visible")))
        # Native MP drawing stretches each axis of the 640x480 screen independently.
        # Percentages of the full viewport preserve that mapping at any aspect ratio.
        for axis, prop, extent in (("x", "left", 640), ("y", "top", 480),
                                   ("w", "width", 640), ("h", "height", 480)):
            props[prop] = ui.length(0, "%")
            value = S(doc.number(name + "_" + axis))
            doc.bind(name + "." + prop, name, prop, op("*", value, 100 / extent))
        tint = [S(doc.number(name + "_" + channel, 1)) for channel in "rgba"]
        doc.bind(name + ".tint", name, "image-color", tint)
        doc.bind(name + ".image", name, "image", S(doc.string(name + "_image", "_white")))
        layers.append(ui.picture(name, "_white", props, fit="fill"))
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
        ("bot", "panel", 105, 40, 240, 128),
        ("okButton", "accent", 125, 134, 200, 30),
        ("voice", "panel", 10, 100, 180, 260),
    ):
        props = ui.absolute(ui.length(x * 100 / 640, "%"), ui.length(y * 100 / 480, "%"),
                            ui.length(width * 100 / 640, "%"), ui.length(height * 100 / 480, "%"))
        props["display"] = ui.keyword("none")
        doc.show(key, S(doc.boolean(key)))
        image = panel_material(academy, "menu_buttonback") if key == "okButton" else S(doc.string(source, "_white"))
        doc.bind(key + ".image", key, "image", image)
        layers.append(ui.picture(key, "_white", props, fit="fill"))
    props = ui.absolute(ui.length(10 * 100 / 640, "%"), ui.length(105 * 100 / 480, "%"),
                        ui.length(180 * 100 / 640, "%"), ui.length(26 * 100 / 480, "%"))
    props["display"] = ui.keyword("none")
    doc.show("voiceTitle", S(doc.boolean("voice")))
    doc.bind("voiceTitle.height", "voiceTitle", "height",
             op("select", S(doc.boolean("voiceGroup")), 48 * 100 / 480, 26 * 100 / 480))
    layers.append(ui.picture("voiceTitle", "q4-decl/jk3/hud/player/menu_blendbox", props, fit="fill"))
    return doc.build(ui.group("popup-root", ui.FULL, layers))


def force_allocation_document() -> dict:
    """Retained ingame_playerforce panel and the three ownerdraw ranks on each visible row."""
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
        if key.startswith("rank_"):
            props["image-blend"] = ui.keyword("additive")
        doc.bind(key + ".left", key, "left", op("+", 50, op("*", unit, (x - 320) * 100 / 640)))
        doc.bind(key + ".width", key, "width", op("*", unit, width * 100 / 640))
        doc.bind(key + ".image", key, "image", image if isinstance(image, dict) else S(doc.string(image, "_white")))
        layers.append(ui.picture(key, "_white", props, fit="fill"))

    layer("panel", 105, 40, 430, 425, "backdrop", hidden=False)
    layer("playerconfigtitle", 125, 45, 390, 28, panel_material(academy, "menu_blendbox"), hidden=False)
    dark = S(doc.boolean("darkSide"))
    side = op("select", dark, panel_material(academy, "menu_blendboxr"), panel_material(academy, "menu_blendbox"))
    layer("academySide", 105, 125, 225, 20, side, visible=op("&&", active, academy))
    layer("outcastSide", 125, 125, 400, 20, side, visible=op("&&", active, op("!", academy)))
    layer("applyjoinbutton", 245, 410, 150, 32, button)
    # ingame_playerforce.menu uses the same feeder at two different offsets.
    # Preserve the title-specific field and Save button instead of scaling
    # their hit boxes independently from the bitmap text.
    first = op("select", academy, 121, 125)
    selected = S(doc.number("selection", -1))
    thumb = S(doc.number("thumb", 17))

    def cell(key, x, y, width, height, image=None, tint=(1, 1, 1, 1), additive=False, visible=active):
        props = ui.absolute(ui.length(0, "%"), ui.length(0, "%"), ui.length(0, "%"), ui.length(height*100/480, "%"))
        props["display"] = ui.keyword("none")
        props["image-color"] = ui.colour(list(tint))
        if additive:
            props["image-blend"] = ui.keyword("additive")
        doc.show(key, visible)
        doc.bind(key + ".left", key, "left", op("+", 50, op("*", unit, op("*", op("-", op("+", first, x), 320), 100/640))))
        doc.bind(key + ".top", key, "top", op("*", y, 100/480))
        doc.bind(key + ".width", key, "width", op("*", unit, width*100/640))
        if image:
            doc.bind(key + ".image", key, "image", image if isinstance(image, dict) else S(doc.string(image, "_white")))
        layers.append(ui.picture(key, "_white", props, fit="fill"))

    cell("fcflist", 0, 170, 185, 110, tint=(0, 0, .5, .25))
    hover = S(doc.boolean("templateHover"))
    for edge, x, y, w, h in (("top", 0, 170, 185, 1), ("bottom", 0, 279, 185, 1),
                             ("left", 0, 171, 1, 108), ("right", 184, 171, 1, 108)):
        cell("fcf-" + edge, x, y, w, h, tint=(.5, .5, .5, 1))
        doc.bind("fcf-" + edge + ".tint", "fcf-" + edge, "image-color",
                 [op("select", hover, value, .5) for value in (1, 0, 0)] + [1])
    cell("fcf-up", 168, 171, 16, 16, "scrollbar_arrow_up_a")
    cell("fcf-track", 168, 186, 16, 79, "scrollbar", additive=True)
    cell("fcf-down", 168, 263, 16, 16, "scrollbar_arrow_dwn_a")
    cell("fcf-thumb", 168, op("+", 170, thumb), 16, 16, "scrollbar_thumb", additive=True)
    cell("fcf-selected", 3, op("+", 173, op("*", selected, 17)), 165, 17, tint=(.25, .464, .578, .5),
         visible=op("&&", active, op("&&", op(">=", selected, 0), op("<", selected, 6))))
    cell("templatesavebutton", 0, op("select", academy, 320, 340), 185, 32, button,
         visible=op("&&", active, S(doc.boolean("saveFocus"))))
    size = 16
    for row, y in enumerate((170, 187, 204, 221, 238, 263, 280, 297, 314, 331, 356, 373, 390)):
        for step in range(3):
            key = f"rank_{row}_{step}"
            layer(key, 450 + step * (size + 4), y, size, size, key + "_image")
            value = S(doc.number(key + "_tint", 1))
            doc.bind(key + ".tint", key, "image-color", [value, value, value, 1])
    return doc.build(ui.group("force-root", ui.FULL, layers))
