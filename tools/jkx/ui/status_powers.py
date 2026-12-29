# Copyright (C) 2026 JKX
"""Arena holocrons, active Force powers, timed items and Academy pickups."""

import build_retained_screens as ui
from panels import rect
from remastered_hud_base import AND, BOUND_TEXT, HudDocument, S, anchor, op, u


def document():
    doc = HudDocument("jkx.status_powers")
    for key in ("top", "bottom", "left", "right", "scale"):
        doc.number("hud." + key, 1 if key == "scale" else 0)
    phase = S(doc.string("phase"))
    layers = []

    def page(name, edge, when, children):
        panel = anchor(doc, edge, children, ident=name)
        panel["properties"]["display"] = ui.keyword("none")
        doc.show(name, op("==", phase, when))
        layers.append(panel)

    def icon(key, box, condition=None):
        doc.bind(key + ".image", key, "image", S(doc.string(key)))
        if condition is not None:
            box["display"] = ui.keyword("none")
            doc.show(key, condition)
        return ui.picture(key, "", box, fit="fill")

    # CG_DrawHolocronIcons steps down the left edge, wrapping at nine.
    held = S(doc.number("heldCount"))
    page("holocrons", "tl", "force", [
        icon(f"held{i}", rect(10 + i // 9 * 42, 10 + i % 9 * 42, 40, 40), op(">", held, i))
        for i in range(18)])

    active = []
    count = S(doc.number("activeCount"))
    # Seven duration powers plus Rage recovery, in forcePowerSorted order.
    for i in range(8):
        name = f"active{i}"
        active.append(icon(name, rect(0, 0, 40, 40), op(">", count, i)))
        doc.bind(name + ".x", name, "left", op("*", u(1), S(doc.number(f"activeX{i}"))))
        doc.bind(name + ".y", name, "top", op("*", u(1), S(doc.number("activeY"))))
    page("powers", "bl", "force", active)

    # CG_DrawPowerupIcons receives the stack bottom after the scoreboard
    # and vote lines. Raven advances by 64 + integer 64/3 per item.
    stack = []
    count = S(doc.number("itemCount"))
    x = 640 - 64 * 1.1
    for i in range(6):
        key = f"item{i}"
        visible = op(">", count, i)
        stack.append(icon(key, rect(x, 0, 64, 64), visible))
        top = op("*", u(1), op("+", S(doc.number("stackTop")), i * (64 + 64 // 3)))
        doc.bind(key + ".top", key, "top", top)
        seconds = S(doc.string(f"seconds{i}"))
        # UI_BIGFONT uses the shadowed medium face here. Flags omit the clock.
        for shift in (2, 0):
            name = key + ("-shadow" if shift else "-time")
            ink = [0, 0, 0, 1] if shift else [1, 1, 1, 1]
            props = {**rect(x + shift, 0, 64, 22), **ui.typeface("lowpixel", u(20), u(20), ink),
                     "text-align": ui.keyword("center"), "display": ui.keyword("none")}
            doc.bind(name + ".text", name, "text", seconds)
            doc.bind(name + ".top", name, "top", op("+", top, u(56 + shift)))
            doc.show(name, AND(visible, op("!=", seconds, "")))
            stack.append(ui.label(name, BOUND_TEXT, props))
    page("stack", "tr", "items", stack)

    pickup = icon("pickupImage", {**rect(573, 300, 48, 48), "opacity": ui.number(1)})
    doc.bind("pickup.alpha", "pickupImage", "opacity", S(doc.number("pickupAlpha")))
    page("pickup", "br", "pickup", [pickup])
    return doc.build(ui.group("powers-root", ui.FULL, layers))
