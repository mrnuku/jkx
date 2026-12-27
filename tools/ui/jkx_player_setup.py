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


def arena_popup_document() -> dict:
    """ingame_addbot and ingame_voicechat artwork in original 640 by 480 coordinates."""
    doc = HudDocument("jkx.arena_popup")
    layers = []
    for key, source, x, y, width, height in (
        ("bot", "panel", 105, 40, 240, 128),
        ("okButton", "accent", 125, 134, 200, 30),
        ("voice", "panel", 10, 100, 180, 260),
    ):
        props = ui.absolute(ui.length(x * 100 / 640, "%"), ui.length(y * 100 / 480, "%"),
                            ui.length(width * 100 / 640, "%"), ui.length(height * 100 / 480, "%"))
        props["display"] = ui.keyword("none")
        if key == "okButton":
            props["image-blend"] = ui.keyword("additive")
        doc.show(key, S(doc.boolean(key)))
        doc.bind(key + ".image", key, "image", S(doc.string(source, "_white")))
        layers.append(ui.picture(key, "_white", props, fit="fill"))
    return doc.build(ui.group("popup-root", ui.FULL, layers))


def force_allocation_document() -> dict:
    """Retained ingame_playerforce panel and the three ownerdraw ranks on each visible row."""
    doc = HudDocument("jkx.force_allocation")
    layers = []
    unit = S(doc.number("unit", 1))

    def layer(key, x, y, width, height, image, *, hidden=True):
        props = ui.absolute(ui.length(0, "%"), ui.length(y * 100 / 480, "%"),
                            ui.length(0, "%"), ui.length(height * 100 / 480, "%"))
        props["image-color"] = ui.colour([1, 1, 1, 1])
        if hidden:
            props["display"] = ui.keyword("none")
            doc.show(key, S(doc.boolean(key)))
        if key != "panel":
            props["image-blend"] = ui.keyword("additive")
        doc.bind(key + ".left", key, "left", op("+", 50, op("*", unit, (x - 320) * 100 / 640)))
        doc.bind(key + ".width", key, "width", op("*", unit, width * 100 / 640))
        doc.bind(key + ".image", key, "image", S(doc.string(image, "_white")))
        layers.append(ui.picture(key, "_white", props, fit="fill"))

    layer("panel", 105, 40, 430, 425, "backdrop", hidden=False)
    layer("applyjoinbutton", 245, 410, 150, 32, "button")
    for title, size in (("jk2", 16), ("jk3", 24)):
        for row, y in enumerate((170, 187, 204, 221, 238, 263, 280, 297, 314, 331, 356, 373, 390)):
            for step in range(3):
                key = f"{title}_{row}_{step}"
                layer(key, 450 + step * (size + 4), y, size, size, key + "_image")
                value = S(doc.number(key + "_tint", 1))
                doc.bind(key + ".tint", key, "image-color", [value, value, value, 1])
    return doc.build(ui.group("force-root", ui.FULL, layers))
