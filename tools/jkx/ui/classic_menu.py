# Copyright (C) 2026 JKX
"""Shared Classic SP and MP menu geometry, feedback and interaction."""

import build_retained_screens as ui
from panels import rect
from retained_join_game import _eq, _s, _sel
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


def dropdown(doc, panel, name, verb, entries, selected, children, caption, gameplay=False, bounds=None):
    doc.actions[verb] = {"operation": "session.menuValue", "input": "number",
                         "arguments": {"command": verb, "value": {"input": "value"}}}
    left, width = bounds or ((181, 141) if gameplay else (188, 120))
    popup, options = choice_popup(name, entries, (width + 20) * 1.5 if bounds else 380 if gameplay else 224)
    popup["properties"].update(left=ui.length(left * 1.5 if bounds else 110 if gameplay else 268),
                               top=ui.length(21 if gameplay else 27))
    for part in ui.walk_nodes(popup):
        props = part["properties"]
        if part["id"].endswith("-label"):
            props.update(ui.typeface("profont", 15, CHOICE_OPTION_H, [.87, .92, 1, 1]))
            props["text-overflow"] = ui.keyword("ellipsis")
        elif part["id"].endswith("-highlight"):
            props["background-color"] = ui.colour([.14, .31, .75, .85])
        elif part["id"].endswith("-selected"):
            props["background-color"] = ui.colour([.24, .20, .58, 1])
        for path in part.get("paths", []):
            if path["id"] == "body":
                path.update(fill=ui.solid(ui.rgb("#06092c")),
                            stroke=ui.stroke(ui.solid(ui.rgb("#6773ed")), 1))
    value = caption(name + "-value", 229974, rect(left, 0, width, 18), [.4, .94, 1, 1],
                    13 if gameplay else 16, "left" if gameplay else "right")
    value["properties"].update({"white-space": ui.keyword("nowrap"), "overflow": ui.keyword("hidden"),
                                "text-overflow": ui.keyword("ellipsis")})
    children.append(value)
    children.append(ui.vector(name + "-arrow", {**rect(left + width + (3 if gameplay else 6), 6, 9, 6), "pointer-events": ui.keyword("none")},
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


def outcast_beam(name, box, red):
    # menu3 is opaque. menu3r adds the second saber over the starfield.
    colors = ("000000", "000000", "000000", "000000", "220301", "5a0700", "8f221d",
              "c7726f", "e5bcba", "e2b2b2", "bc5954", "81160e", "4b0601", "170200",
              "000000", "000000", "000000") if red else (
              "000002", "000002", "000002", "000201", "010042", "0c0da5", "5d5db3",
              "8888ae", "aaa9af", "a2a1af", "7d7daf", "494bb0", "010099", "000026",
              "000000", "000000", "000000")
    edge = {"fraction": 1}
    fill = ui.linear((0, 0), (edge, 0), [(i / 16, ui.rgb("#" + c)) for i, c in enumerate(colors)])
    quad = [(0, 0), (edge, 0), (edge, edge), (0, edge)]
    return ui.vector(name, {**rect(*box), "pointer-events": ui.keyword("none")},
                     [ui.path("beam", quad, fill=fill, **({"blend": "additive"} if red else {}))])


def outcast_sky(name):
    return ui.picture(name, "q4-decl/jk2/controls/menu1",
                      {**ui.FULL, "pointer-events": ui.keyword("none")}, fit="fill")


def graphics(doc, panel, caption, academy):
    # The row numbers also identify the draft controls in Graphics.inl.
    toggle = {0: 41121, 1: 41120}
    rows = [
        ("quality", 989971, {0: 229974, 1: 989960, 2: 989961, 3: 989962, 4: 989963}),
        ("shadow", 233300, {0: 41121, 1: 989970, 2: 989967, 3: 232552}),
        ("sun", 989964, {0: 229914, 512: 989974, 1024: 989975, 2048: 989976, 4096: 989977}),
        ("cascade", 989965, toggle),
        ("pbr", 989972, toggle),
        ("grid", 989968, toggle),
        ("ao", 232633, toggle),
        ("tone", 41084, toggle),
        ("bloom", 41082, toggle),
        ("wind", 989966, toggle),
        ("aa", 989973, {0: 41121, 1: 989978, 2: 989979, 3: 989980, 4: 989981}),
    ]
    nodes = []
    for i, (field, key, values) in enumerate(rows):
        state = "jk.quality" if i == 0 else "jk.gfx." + field
        doc.state[state] = {"type": "number", "initial": 0}
        name = panel + "-" + field
        light = highlight(name + "-light", {**ui.FULL, "opacity": ui.number(0)})
        idle = ([1, .72, .12, 1] if academy else [.235, .882, .847, 1]) if not i else [.74, .81, 1, 1]
        text = caption(name + "-caption", key, rect(7, 0, 199, 18), idle, 16, "left")
        children = [light, text]
        if len(values) > 2:
            verb = {"quality": "jkQuality", "shadow": "jkShadow", "sun": "jkSun", "aa": "jkAA"}[field]
            entries = [(f"#str_{label}", index) for index, label in enumerate(values.values())]
            selected = _s(state)
            if field == "sun":
                # Non-standard console values remain unchanged until explicitly replaced.
                entries.append(("#str_229974", 5, False))
                selected = 5
                for index, size in enumerate(values):
                    selected = _sel(_eq(_s(state), size), index, selected)
            control = dropdown(doc, panel, name, verb, entries, selected, children, caption)
        else:
            doc.events[name] = [{"op": "setState", "values": {"jk.videoRow": 17+i, "jk.optionTitle": 3 if academy else 2}},
                                {"op": "action", "action": "jkVideo"}]
            for value, label in values.items():
                ident = name + "-value" + str(value)
                children.append(caption(ident, label, {**rect(204, 0, 118, 18), "display": ui.keyword("none")}, [.4, .94, 1, 1], 16, "right"))
                doc.bind(ident + ".show", ident, "display", _sel(_eq(_s(state), value), "block", "none"))
            control = {"role": "button", "event": name}
        states = focus_states(doc, name, text, idle, light=light["id"])
        nodes.append(ui.group(name, rect(265 if academy else 294, (188 if academy else 175) + 18*i, 330, 18), children, control={
            **control, "label": "#str_" + str(key), "states": states}))
    return nodes
