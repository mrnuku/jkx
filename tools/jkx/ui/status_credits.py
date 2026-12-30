# Copyright (C) 2026 JKX
"""Closing cards and two-column scroll for both campaigns."""

import build_retained_screens as ui
from remastered_hud_base import HudDocument, S, op, sel, u


def roll(doc):
    lines = S(doc.number("lines"))
    size = op("*", u(1), S(doc.number("size", 15)))
    layers = []
    # CreditText publishes only visible, nonempty lines.
    for i in range(96):
        key = f"line{i}"
        side = S(doc.number(f"side{i}"))
        props = {**ui.absolute(ui.length(.625, "%"), 0, ui.length(98.75, "%"), u(48)),
                 **ui.typeface("lowpixel", u(15), u(15), [.567, .685, 1, 1]),
                 "white-space": ui.keyword("pre"), "display": ui.keyword("none"),
                 "text-align": ui.keyword("center")}
        doc.show(key, op(">", lines, i))
        doc.bind(key + ".text", key, "text", S(doc.string(key)))
        doc.bind(key + ".top", key, "top", op("*", u(1), S(doc.number(f"top{i}"))))
        doc.bind(key + ".align", key, "text-align",
                 sel(op("<", side, 0), "left", sel(op(">", side, 0), "right", "center")))
        for prop in ("font-size", "line-height"):
            doc.bind(key + "." + prop, key, prop, size)
        layers.append(ui.label(key, "#str_230007", props))
    doc.bind("roll.alpha", "roll", "opacity", S(doc.number("alpha", 1)))
    return ui.group("roll", {**ui.FULL, "opacity": ui.number(1)}, layers)


def document():
    doc = HudDocument("jkx.status_credits")
    # The scroll and card rows are laid out for the retail 640x480 view.
    # Keep the two columns together, even across ultrawide displays.
    box = {**ui.absolute(ui.length(50, "%"), ui.length(50, "%"), u(640), u(480)),
           "margin-left": ui.length(-u(320)), "margin-top": ui.length(-u(240)),
           "overflow": ui.keyword("hidden")}
    canvas = ui.group("credits-canvas", box, [roll(doc)])
    return doc.build(ui.group("credits-root", ui.FULL, [canvas]),
                     {"canvas": {"height": u(480), "minWidth": u(640)}})
