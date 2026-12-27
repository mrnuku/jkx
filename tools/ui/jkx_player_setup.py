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
