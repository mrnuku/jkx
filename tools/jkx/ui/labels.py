# Copyright (C) 2026 JKX
"""Localized Jedi menu text and fixed hit rectangles in retail coordinates."""
import re

import build_retained_screens as ui
from panels import rect


def classic_label(ident, key, box, size, tint, *, align="center", face="profont"):
    """Keep long translations within the caption. Font size is in retained dp."""
    if not re.fullmatch(r"#str_\d+", key) or align not in ("left", "center", "right"):
        raise ValueError(f"{ident} requires a localized label and text alignment")
    bounds = rect(*box)
    return ui.label(ident, key, {
        **bounds, **ui.typeface(face, size, bounds["height"]["value"], list(tint)),
        "text-align": ui.keyword(align), "white-space": ui.keyword("nowrap"),
        "overflow": ui.keyword("hidden"), "text-overflow": ui.keyword("ellipsis"),
        "pointer-events": ui.keyword("none"),
    })


def classic_button(doc, ident, key, event, box, size, tint, *, detail=None, highlights=(),
                   align="center", face="profont", focus=(1, 1, 1, 1), disabled=None):
    """Use local decoration bounds, including glows outside the hit rectangle.

    The page owns activation, navigation and audio. Control timelines are
    one-shot states, so they select the menu's focus color without pulsing.
    """
    caption = classic_label(ident + "-title", key, (0, 0, *box[2:]), size, tint, align=align, face=face)
    layers = []
    for node in highlights:
        props = {**node["properties"], "opacity": ui.number(0), "pointer-events": ui.keyword("none")}
        layers.append({**node, "properties": props})

    def feedback(state, color, hot):
        # main.menu uses show/hide on mouseEnter/Exit. Retained timelines
        # require a positive duration and every state must undo every track.
        value = ui.colour(list(color))
        tracks = [ui.track(caption["id"], "color", [(0, value), (1, value)])]
        for node in layers:
            opacity = ui.number(int(hot))
            tracks.append(ui.track(node["id"], "opacity", [(0, opacity), (1, opacity)]))
        return doc.timelines.add(ident + "." + state, 1, tracks)

    idle = feedback("default", tint, False)
    active = feedback("focus", focus, True)
    states = {"default": idle, "focus": active, "hover": active, "pressed": active,
              "disabled": idle if disabled is None else feedback("disabled", disabled, False)}
    control = {"role": "button", "label": key, "event": event, "states": states}
    if detail is not None:
        control["detail"] = detail
    return ui.group(ident, rect(*box), [*layers, caption], control=control)
