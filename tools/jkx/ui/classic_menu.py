# Copyright (C) 2026 JKX
"""Shared Classic SP and MP menu geometry, feedback and interaction."""

import build_retained_screens as ui
from panels import rect
from retained_join_game import _s, _sel
from retained_mp_menus import choice_popup, CHOICE_OPTION_H
from ticks import _strip


def canvas(*, clip=True):
    """Keep the original 640×480 controls centered in the 720-unit RmlUi viewport."""
    props = {**ui.absolute(top=0, width=960, height=720), "left": ui.length(50, "%"),
             "margin-left": ui.length(-480)}
    if clip:
        props["overflow"] = ui.keyword("hidden")
    return props


def focus_states(doc, name, text, idle, *, light=None, active=(1, 1, 1, 1)):
    states = {}
    for mode in ("default", "hover", "focus", "pressed", "disabled"):
        hot = mode in ("hover", "focus", "pressed")
        changes = [(light, "opacity", ui.number(int(hot)))] if light else []
        changes.append((text["id"], "color", ui.colour(list(active) if hot else idle)))
        states[mode] = changes
    return doc.states(name, states)


def highlight(name, bounds):
    return _strip(name, {**bounds, "pointer-events": ui.keyword("none")},
                  ("#000004", "#092462", "#0b3f9f", "#092462", "#000004"),
                  ((0, 0), (.24, .8), (.5, 1), (.76, .8), (1, 0)))


def dropdown(doc, panel, name, verb, entries, selected, children, caption, gameplay=False):
    doc.actions[verb] = {"operation": "session.menuValue", "input": "number",
                         "arguments": {"command": verb, "value": {"input": "value"}}}
    popup, options = choice_popup(name, entries, 380 if gameplay else 224)
    popup["properties"].update(left=ui.length(110 if gameplay else 268), top=ui.length(21 if gameplay else 27))
    for part in ui.walk_nodes(popup):
        props = part["properties"]
        if part["id"].endswith("-label"):
            props.update(ui.typeface("profont", 15, CHOICE_OPTION_H, [.87, .92, 1, 1]))
        elif part["id"].endswith("-highlight"):
            props["background-color"] = ui.colour([.14, .31, .75, .85])
        elif part["id"].endswith("-selected"):
            props["background-color"] = ui.colour([.24, .20, .58, 1])
        for path in part.get("paths", []):
            if path["id"] == "body":
                path.update(fill=ui.solid(ui.rgb("#06092c")),
                            stroke=ui.stroke(ui.solid(ui.rgb("#6773ed")), 1))
    children.append(caption(name + "-value", 229974, rect(181, 0, 141, 18) if gameplay else rect(188, 0, 120, 18), [.4, .94, 1, 1], 13 if gameplay else 16, "left" if gameplay else "right"))
    children.append(ui.vector(name + "-arrow", {**rect(325 if gameplay else 314, 6, 9, 6), "pointer-events": ui.keyword("none")},
                              [ui.path("down", [(0, 0), (12, 0), (6, 7)], fill=ui.solid([1, .7, .12, 1]))]))
    children.append(popup)
    control = {"role": "choice", "action": verb, "value": selected,
               "parts": {part: name + "-" + part for part in ("popup", "viewport", "content", "value")},
               "options": options, "visibleRows": min(7, len(entries)), "placementBounds": panel,
               "scrollbar": {"track": name + "-scroll-track", "thumb": name + "-scroll-thumb",
                             "lineStep": CHOICE_OPTION_H, "minimumThumb": 24}}
    return control


def entrance(doc, frame, visible, events=("onActivate",)):
    """Animate only the content layer. Leave the sky and input ownership in place."""
    doc.state.setdefault("motion_reduced", {"type": "boolean", "initial": False,
                                            "cvar": "ui_retainedReducedMotion"})
    ident = frame["id"]
    name = ident + "-enter"
    frame["properties"].update({"opacity": ui.number(1), "transform": ui.transform()})
    doc.timelines.add(name, 250, [
        ui.track(ident, "opacity", [(0, ui.number(.16)), (150, ui.number(.93)), (250, ui.number(1))]),
        ui.track(ident, "transform", [(0, ui.transform(ty=18)), (150, ui.transform(ty=2)), (250, ui.transform())]),
    ])
    for event in events:
        doc.events.setdefault(event, []).append({
            "op": "if", "condition": {"op": "&&", "args": [visible, {"op": "!", "args": [_s("motion_reduced")]}]},
            "then": [{"op": "playTimeline", "timeline": name}]})


def wide_frame(doc, frame, visible, background, events=("onActivate",)):
    """The same centered control canvas can host either title."""
    frame["properties"].pop("background-color", None)
    backdrop = background(frame["id"] + "-sky")
    backdrop["properties"]["display"] = ui.keyword("none")
    doc.bind(backdrop["id"] + ".show", backdrop["id"], "display", _sel(visible, "block", "none"))
    entrance(doc, frame, visible, events)
    return [backdrop, frame]
