# Copyright (C) 2026 JKX
"""Academy Siege round and reinforcement timer using the converted menu rectangles."""

import build_retained_screens as ui
from remastered_hud_base import HudDocument, S, op, sel, text_box, u


def round_document():
    """ui/jamp/siege_msg.menu. The popup origin is (158, 80)."""
    doc = HudDocument("jkx.classic_round")
    layers = []
    focus = S(doc.boolean("focus"))

    def box(x, y, w, h):
        return ui.absolute(ui.length((158 + x) * 100 / 640, "%"), ui.length((80 + y) * 100 / 480, "%"),
                           ui.length(w * 100 / 640, "%"), ui.length(h * 100 / 480, "%"))

    for name, bounds, color in (("border", (10, 15, 300, 320), [.388, .396, .925, 1]),
                                ("window", (15, 20, 290, 310), [.015, .015, .229, 1])):
        layers.append(ui.group(name, {**box(*bounds), "background-color": ui.colour(color)}))

    def caption(key, y, width, shadow):
        # Item_Text_AutoWrapped_Paint advances the localized message by
        # the font height plus five units. Reserve the button's hit area.
        wrap = key == "message"
        line = 23 if wrap else 18
        for offset in ((shadow, 0) if shadow else (0,)):
            name = key + ("-shadow" if offset else "-text")
            props = {**box(160 - width / 2 + offset, y + offset, width, 215 if wrap else line),
                     **ui.typeface("lowpixel", u(18), u(line), [.15, .15, .15, 1] if offset else [1] * 4),
                     "text-align": ui.keyword("center"), "overflow": ui.keyword("hidden"),
                     "white-space": ui.keyword("pre-wrap" if wrap else "nowrap")}
            if key == "okay":
                doc.bind(name + ".ink", name, "color", [sel(focus, 1, c) for c in (.79, .64, .22, 1)])
            doc.bind(name + ".text", name, "text", S(doc.string(key)))
            layers.append(ui.label(name, "#str_230007", props))

    caption("title", 50, 290, 2)
    caption("message", 80, 200, 1)
    # Preserve the animated ui.shader stages shared with player setup.
    props = {**box(118, 295, 85, 26), "display": ui.keyword("none")}
    layers.append(ui.picture("button-glow", "q4-decl/jk3/hud/player/menu_buttonback", props, fit="fill"))
    doc.show("button-glow", focus)
    caption("okay", 295, 200, 0)
    return doc.build(ui.group("round-root", ui.FULL, layers))


def document():
    doc = HudDocument("jkx.status_siege")
    dx = op("/", S(doc.number("hud.width")), 640)
    for key in ("frame", "timer"):
        for field in "xywhrgba":
            doc.number(key + "." + field)
    lift = op("max", 0, op("-", S(doc.number("stack")), S("frame.y")))

    def place(node, key, shadow=0):
        name = node["id"]
        for prop, field, unit in (("left", "x", dx), ("top", "y", u(1)), ("width", "w", dx), ("height", "h", u(1))):
            value = S(key + "." + field)
            if field == "y":
                value = op("+", lift, value)
            delta = u(shadow) if field in "xy" else 0
            doc.bind(name + "." + prop, name, prop, op("+", delta, op("*", unit, value)))
        tint = [S(key + "." + field) for field in "rgba"]
        if shadow:
            tint[:3] = [.15, .15, .15]
        doc.bind(name + ".tint", name, "image-color" if key == "frame" else "color", tint)
        return node

    white = [1, 1, 1, 1]
    frame = ui.picture("dial", "", {**ui.absolute(0, 0, 0, 0), "display": ui.keyword("none"), "image-color": ui.colour(white)}, fit="fill")
    doc.bind("dial.image", "dial", "image", S(doc.string("frame")))
    doc.show("dial", op("!=", S("frame"), ""))
    layers = [place(frame, "frame")]
    value = S(doc.string("timer"))
    size = op("min", op("*", 27, S(doc.number("hud.scale", 1))), op("*", .32, op("*", dx, S("timer.w"))))
    for name in ("shadow", "remaining"):
        label = text_box(name, None, face="lowpixel", size=27, colour=white, x=0, baseline=0)
        doc.bind(name + ".text", name, "text", value)
        for prop in ("font-size", "line-height"):
            doc.bind(name + "." + prop, name, prop, size)
        layers.append(place(label, "timer", 1 if name == "shadow" else 0))
    return doc.build(ui.group("siege-root", ui.FULL, layers))
