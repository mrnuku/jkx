# Copyright (C) 2026 JKX
"""Outcast and Academy network indicators on the 640 by 480 arena canvas."""

import build_retained_screens as ui
from remastered_hud_base import HudDocument, S, op


def lagometer_top(doc):
    # CG_DrawLagometer in both titles starts at 480 - 144. Reserve a
    # four-unit gap only where a scaled status dial would reach the graph.
    return op("min", 336, op("-", 480 - 48 - 4, S(doc.number("dialHeight"))))


def hacking_document() -> dict:
    """Academy's CG_DrawHaqrBar on the projected arena reticle."""
    doc = HudDocument("jkx.arena_hacking")
    layers = []
    x, y, fill, side, edge = (S(doc.number(name)) for name in ("left", "top", "fill", "side", "edge"))
    black = [0, 0, 0, 1]
    for key, left, top, width, height, colour in (
        ("upper", x, y, 50, edge, black),
        ("lower", x, op("+", y, op("-", 5, edge)), 50, edge, black),
        ("start", x, y, side, 5, black),
        ("end", op("+", x, op("-", 50, side)), y, side, 5, black),
        ("remaining", op("+", x, 1), op("+", y, 1), op("max", 0, op("-", fill, 1)), 4, [1, 1, 0, .4]),
        ("elapsed", op("+", x, fill), op("+", y, 1), op("max", 0, op("-", 49, fill)), 4, [.5, .5, .5, .1]),
        ("hacker", x, op("-", y, 50), 50, 50, None),
    ):
        props = {"position": ui.keyword("absolute")}
        for prop, value, extent in (("left", left, 640), ("top", top, 480),
                                    ("width", width, 640), ("height", height, 480)):
            if isinstance(value, int):
                props[prop] = ui.length(value * 100 / extent, "%")
            else:
                props[prop] = ui.length(0, "%")
                doc.bind(key + "." + prop, key, prop, op("*", value, 100 / extent))
        if colour:
            props["background-color"] = ui.colour(colour)
            layers.append(ui.group(key, props))
        else:
            layers.append(ui.picture(key, "q4-decl/jk3/hud/siege/gfx/mp/c_icon_tech", props, fit="fill"))
    return doc.build(ui.group("hacking-root", ui.FULL, layers))


def network_document() -> dict:
    doc = HudDocument("jkx.arena_network")
    layers = []
    doc.bind("lag.top", "lag", "top", op("*", lagometer_top(doc), 100 / 480))
    for key, top in (("lag", 336), ("net", 432)):
        props = ui.absolute(ui.length(92.5, "%"), ui.length(top * 100 / 480, "%"),
                            ui.length(7.5, "%"), ui.length(10, "%"))
        props["display"] = ui.keyword("none")
        doc.show(key, S(doc.boolean(key)))
        doc.bind(key + ".image", key, "image", S(doc.string(key + "Image")))
        layers.append(ui.picture(key, "_white", props, fit="fill"))
    return doc.build(ui.group("network-root", ui.FULL, layers))
