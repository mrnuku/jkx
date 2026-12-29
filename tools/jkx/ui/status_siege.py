# Copyright (C) 2026 JKX
"""Academy Siege round and reinforcement timer using the converted menu rectangles."""

import build_retained_screens as ui
from remastered_hud_base import HudDocument, S, op, text_box, u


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
