# Copyright (C) 2026 JKX
"""SP camera bars, CG_DrawScrollText and CG_DrawCenterString."""

import build_retained_screens as ui
from remastered_hud_base import BOUND_TEXT, HudDocument, S, op, u


def document():
    doc = HudDocument("jkx.status_messages")
    phase = S(doc.string("phase"))
    layers = []

    def length(key, initial=0):
        return op("*", u(1), S(doc.number(key, initial)))

    # CGCam_Disable uses different heights from the opening in Academy.
    # Bars span the whole frame even when the status instruments are scaled.
    for edge in ("top", "bottom"):
        name = "bar" + edge.title()
        props = {**ui.absolute(left=0, right=0, height=0, **{edge: 0}),
                 "display": ui.keyword("none"), "background-color": ui.colour([0, 0, 0, 1])}
        doc.bind(name + ".height", name, "height", length(name))
        doc.bind(name + ".color", name, "background-color", [0, 0, 0, S(doc.number("alpha", 1))])
        doc.show(name, op("==", phase, "bars"))
        layers.append(ui.group(name, props))

    tint = [S(doc.number(channel, 1)) for channel in ("red", "green", "blue", "alpha")]
    for name in ("scroll", "center"):
        inset = ui.length(8 / 640 * 100, "%") if name == "scroll" else 0
        props = {**ui.absolute(left=inset, right=inset, top=0),
                 **ui.typeface("lowpixel", u(20), u(20), [1, 1, 1, 1]),
                 "white-space": ui.keyword("pre"), "display": ui.keyword("none"),
                 "text-align": ui.keyword("left" if name == "scroll" else "center")}
        doc.show(name, op("==", phase, name))
        doc.bind(name + ".text", name, "text", S(doc.string("message")))
        doc.bind(name + ".top", name, "top", length("messageTop"))
        doc.bind(name + ".font", name, "font-size", length("fontSize", 20))
        doc.bind(name + ".line", name, "line-height", length("lineHeight", 20))
        doc.bind(name + ".tint", name, "color", tint)
        layers.append(ui.label(name, BOUND_TEXT, props))
    return doc.build(ui.group("messages-root", ui.FULL, layers))
