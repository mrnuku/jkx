# Copyright (C) 2026 JKX
"""Academy front-end geometry and the JKX graphics editor."""
from math import cos, sin, tau

import build_retained_screens as ui
from panels import rect
from retained_mp_menus import choice_popup, CHOICE_OPTION_H
from retained_join_game import _eq, _s, _sel
from ticks import _strip


def sky(name):
    """Continue the title rails to the viewport edges around a fixed-size holoprojector."""
    end = {"fraction": 1}
    def at(offset):
        return {"fraction": .5, "dp": offset}
    paths = [ui.path("sky", [(0, 0), (end, 0), (end, end), (0, end)],
                     fill=ui.linear((0, 0), (0, end), [(0, ui.rgb("#010127")), (.25, ui.rgb("#010127")), (.48, ui.rgb("#101653")),
                                                      (.75, ui.rgb("#080d36")), (1, ui.rgb("#020318"))]))]
    for sign, side in ((-1, "left"), (1, "right")):
        edge = 0 if sign < 0 else end
        def rail(tag, points, color, width):
            paths.append(ui.path(side + tag, points, closed=False,
                                 stroke=ui.stroke(ui.solid(ui.rgb(color)), width)))
        for j in range(3):
            x = 340 + j * 12
            y = 22 + j * 9
            rail("header" + str(j), [(edge, y), (at(sign * (x + 82)), y),
                                    (at(sign * x), 164 + j * 6), (at(sign * 205), 164 + j * 6)],
                 ("#3037a1", "#212781", "#151d6e")[j], 2 if not j else 1)
            rail("base" + str(j), [(edge, 698 - j * 9), (at(sign * (x + 82)), 698 - j * 9),
                                    (at(sign * x), 596 - j * 6), (at(sign * 270), 596 - j * 6)],
                 ("#3037a1", "#212781", "#151d6e")[j], 2 if not j else 1)
        for j in range(2):
            x = 460 - j * 12
            rail("wing" + str(j), [(edge, 300 + 9 * j), (at(sign * (x+50)), 300 + 9 * j),
                                   (at(sign * x), 360), (at(sign * x), 438),
                                   (at(sign * (x+50)), 498 - 9 * j), (edge, 498 - 9 * j)],
                 ("#4148b7", "#242a89")[j], 2)
        for i in range(17):
            x = 482 + i * 9
            rail("tick" + str(i), [(at(sign * x), 403), (at(sign * x), 391 if i % 4 == 0 else 397)],
                 "#5764cf", 2)
    return ui.vector(name, {**ui.FULL, "pointer-events": ui.keyword("none")}, paths)


APERTURE = [(-22.5, 22.5, 130), (22.5, 157.5, 148.3),
            (157.5, 202.5, 130), (202.5, 337.5, 148.3)]


def movie_window(movie):
    # Clip the moving image to the same stepped aperture as the reticle.
    circle = [(180.4 + radius*cos(angle*tau/360), 194 + radius*sin(angle*tau/360))
              for start, end, radius in APERTURE
              for angle in (start + (end-start)*i/72 for i in range(73))]
    movie["properties"].update(rect(0, 0, 256, 256))
    return ui.group(movie["id"] + "-window", {**rect(200, 144, 256, 256),
                    "pointer-events": ui.keyword("none")}, [movie],
                    mask={"paths": [ui.path("disc", circle, fill=ui.solid([1, 1, 1, 1]))]})


def projector(doc, name, rim):
    """main.menu uses a stationary reticle and a separately rotating bezel."""
    paths = []
    ink = "#6464eb"
    center = 192 if rim else 180

    def point(radius, degrees):
        a = degrees * tau / 360
        return (round(center + radius*cos(a), 3), round(center + radius*sin(a), 3))

    def line(points, width, opacity=1, closed=False):
        paths.append(ui.path("line" + str(len(paths)), points, closed=closed,
                             stroke=ui.stroke(ui.solid(ui.rgb(ink, opacity)), width)))

    def arc(radius, start, end, width, opacity=1):
        steps = max(1, round((end-start)/2))
        circle = end-start == 360
        line([point(radius, start + (end-start)*i/steps)
              for i in range(steps if circle else steps+1)], width, opacity, circle)

    if rim:
        # Angles are clockwise from the right. The three graduated scales
        # on the original bezel use different widths and spacing.
        arc(162, 0, 360, 1.8)
        arc(176, 0, 360, 1.8)
        arc(165, 303.8, 370.6, 8)
        arc(163.4, 15.4, 106.8, 4.8)
        arc(175, 15.4, 106.8, 3.8)
        for i in range(19):
            angle = 16.1 + 5*i
            line([point(165, angle), point(174, angle)], 3.5)
        arc(173.6, 109.7, 136.4, 6)
        for angle in (111, 135, 240, 300.2):
            line([point(162, angle), point(176, angle)], 7.6)
        line([point(162, 138), point(176, 138)], 2)
        arc(166, 139.8, 225, 9.7)
        for i in range(15):
            arc(174.4, 143.5 + 5*i, 147 + 5*i, 2.7)
        for start in (225, 299):
            arc(174.8, start, start+16, 3.6)
        arc(163.1, 238.6, 301.5, 4)
        for angle in range(250, 300, 10):
            line([point(171, angle), point(176, angle)], 3.5)
        # Invert the shader's UV rotation for geometry rotating over the movie.
        end = ui.transform()
        end["value"][4] = 360
        doc.timelines.add(name + "-turn", 72000, [
            ui.track(name, "transform", [(0, ui.transform()), (72000, end)])
        ], iterations=0)
        doc.events.setdefault("onActivate", []).append({"op": "playTimeline", "timeline": name + "-turn"})
        props = {**rect(193, 145, 256, 256), "transform": ui.transform()}
    else:
        for radius in (37.2, 64.5, 110.2):
            arc(radius, 0, 360, 1, .84)
        for i in range(8):
            radius = 130 if i in (0, 1, 7) else 148.3
            line([point(radius, i*22.5), point(radius, i*22.5+180)], 1, .78)
        for start, end, radius in APERTURE:
            arc(radius, start, end, 4)
            line([point(128, start), point(150.3, start)], 4)
        props = ui.absolute(300.4, 230, 360, 360)
    return ui.vector(name, {**props, "pointer-events": ui.keyword("none")}, paths)


def wings(name, sides=(-1, 1)):
    """Four backlit button plates follow the rim of the Academy projector."""
    paths = []
    for side in sides:
        for half in (-1, 1):
            # Points run from the outer corner to the ring, along the arc,
            # then back around the inset separating the two buttons.
            points = [(432, 125), (135, 125)]
            points.extend((x, (184**2-x*x)**.5) for x in range(136, 183, 2))
            points.extend([(380, 27), (380, 0), (432, 0)])
            outline = [(480 + side*x, 410 + half*y) for x, y in points]
            tag = ("left" if side < 0 else "right") + ("Top" if half < 0 else "Bottom")
            paths.append(ui.path(tag + "glow", outline, stroke=ui.stroke(ui.solid([.22,.25,1,.28]), 9)))
            paths.append(ui.path(tag, outline,
                                 fill=ui.linear((0, 410), (0, 410 + half*125),
                                                [(0, ui.rgb("#10154a")), (.4, ui.rgb("#030526")),
                                                 (1, ui.rgb("#090d39"))]),
                                 stroke=ui.stroke(ui.solid(ui.rgb("#636ce4")), 3)))
    return ui.vector(name, {**ui.FULL, "pointer-events": ui.keyword("none")}, paths)


def highlight(name, bounds):
    return _strip(name, {**bounds, "pointer-events": ui.keyword("none")},
                  ("#000004", "#092462", "#0b3f9f", "#092462", "#000004"),
                  ((0, 0), (.24, .8), (.5, 1), (.76, .8), (1, 0)))


def header(name):
    paths = []
    for i, y in enumerate((126, 150)):
        paths.append(ui.path("line" + str(i), [(0, y*1.5), (960, y*1.5)], closed=False,
                             stroke=ui.stroke(ui.solid(ui.rgb("#525bd1")), 2)))
    return ui.vector(name, {**ui.FULL, "pointer-events": ui.keyword("none")}, paths)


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


def graphics(doc, panel, caption):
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
        idle = [1, .72, .12, 1] if not i else [.74, .81, 1, 1]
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
            doc.events[name] = [{"op": "setState", "values": {"jk.videoRow": 17+i, "jk.optionTitle": 3}},
                                {"op": "action", "action": "jkVideo"}]
            for value, label in values.items():
                ident = name + "-value" + str(value)
                children.append(caption(ident, label, {**rect(204, 0, 118, 18), "display": ui.keyword("none")}, [.4, .94, 1, 1], 16, "right"))
                doc.bind(ident + ".show", ident, "display", _sel(_eq(_s(state), value), "block", "none"))
            control = {"role": "button", "event": name}
        states = doc.states(name, {
            mode: [(light["id"], "opacity", ui.number(int(hot))),
                   (text["id"], "color", ui.colour([1, 1, 1, 1] if hot else idle))]
            for mode, hot in (("default", False), ("hover", True), ("focus", True),
                              ("pressed", True), ("disabled", False))
        })
        nodes.append(ui.group(name, rect(265, 188 + 18*i, 330, 18), children, control={
            **control, "label": "#str_" + str(key), "states": states}))
    return nodes

def entrance(doc, frame, academy, events=("onActivate",)):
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
            "op": "if", "condition": {"op": "&&", "args": [academy, {"op": "!", "args": [_s("motion_reduced")]}]},
            "then": [{"op": "playTimeline", "timeline": name}]})


def wide_frame(doc, frame, academy, events=("onActivate",)):
    """The same centered control canvas can host either title."""
    frame["properties"].pop("background-color", None)
    backdrop = sky(frame["id"] + "-sky")
    backdrop["properties"]["display"] = ui.keyword("none")
    doc.bind(backdrop["id"] + ".show", backdrop["id"], "display", _sel(academy, "block", "none"))
    entrance(doc, frame, academy, events)
    return [backdrop, frame]


def vector_layers(page):
    """Keep authored rectangles, visibility and transition targets on the outer node."""
    from scrollbar import _variants
    nodes = {n["id"]: n for n in ui.walk_nodes(page["root"])}
    for binding in list(page.get("bindings", [])):
        if binding["property"] != "image":
            continue
        choices = list(_variants(binding["value"]))
        if len(choices) != 1:
            continue
        source, condition = choices[0]
        if not isinstance(source, str) or not source.startswith("q4-decl/jk3/"):
            continue
        leaf = source.rsplit("/", 1)[-1]
        node = nodes[binding["node"]]
        props = node["properties"]
        if leaf in ("main_background", "main_centerblue"):
            # The viewport sky supplies the background and central blue falloff.
            page["bindings"].remove(binding)
            for key in ("image", "image-fit", "image-color"):
                props.pop(key, None)
            node.update(type="group", children=[])
            continue
        if leaf not in ("menu_buttonback", "menu_blendbox", "menu_blendbox2") or "image-color" in props:
            continue
        overlay = highlight(node["id"] + "-strip", ui.FULL)
        if condition is None:
            page["bindings"].remove(binding)
        else:
            overlay["properties"]["display"] = ui.keyword("none")
            binding.update(node=overlay["id"], property="display", value=_sel(condition, "block", "none"))
        props.pop("image", None)
        props.pop("image-fit", None)
        node.update(type="group", children=[overlay])


def closing_frame(doc):
    layers = []
    for side, sign in (("left", -1), ("right", 1)):
        plate = wings("jk3-" + side + "-plate", (sign,))
        plate["properties"]["transform"] = ui.transform(tx=480 * sign)
        layers.append(plate)
    disc = [projector(doc, "rank-rim", True), projector(doc, "rank-reticle", False)]
    layers.append(ui.group("rank-disc", {**ui.FULL, "transform": ui.transform(),
                                         "pointer-events": ui.keyword("none")}, disc))
    return ui.group("rank-projector", {**ui.FULL, "opacity": ui.number(0),
                                       "pointer-events": ui.keyword("none")}, layers)


def close_tracks():
    # Keep both halves moving outwards independently as in newgame_first.
    # The projector is 50 dp below the center of the 960 x 720 canvas.
    tracks = [ui.track("rank-projector", "opacity", [(0, ui.number(1)), (410, ui.number(1)), (500, ui.number(0))]),
              ui.track("rank-disc", "transform", [(0, ui.transform()), (500, ui.transform(1, 49, .01, .01))])]
    for side, sign in (("left", -1), ("right", 1)):
        tracks.append(ui.track("jk3-" + side + "-plate", "transform",
                               [(0, ui.transform()), (500, ui.transform(tx=480 * sign))]))
    return [{**channel, "fixedStart": True, "paintSteps": 25} for channel in tracks]


def editor_art(name, material, box):
    """Trace the static rails in player2, character and saber menu coordinates."""
    paths = []

    def outline(tag, points, width=3, closed=True, alpha=1):
        paths.append(ui.path(tag, [(1.5*x, 1.5*y) for x, y in points], closed=closed,
                             stroke=ui.stroke(ui.solid([.46, .46, .94, alpha]), width)))

    def inset(tag, x, y, w, h):
        corners = [(x, y), (x+w, y), (x+w, y+h), (x, y+h)]
        paths.append(ui.path(tag, [(1.5*a, 1.5*b) for a, b in corners],
                             fill=ui.linear((0, 1.5*y), (0, 1.5*(y+h)),
                                            [(0, [.36, .36, .64, .62]), (1, [.25, .25, .52, .68])]),
                             stroke=ui.stroke(ui.solid(ui.rgb("#bbbaff")), 1.6)))

    if material in ("charmenu", "sabermenu_back"):
        # The faint radial linework lies behind the translucent preview wells.
        for r in (160, 176):
            outline("dial" + str(r), [(320+r*cos(i*tau/96), 262+r*sin(i*tau/96))
                                       for i in range(96)], 4, alpha=.13)
        if material == "charmenu":
            for i, (y, height, bevel) in enumerate(((77, 46, 14), (133, 100, 8), (241, 179, 9))):
                end = y + height
                outline("tray" + str(i), [(16, y), (340, y), (340+bevel, y+height*.24),
                                          (340+bevel, end-height*.24), (340, end), (16, end),
                                          (16-bevel, end-height*.24), (16-bevel, y+height*.24)], 4)
                inset("selection" + str(i), 25, y+7, 306, height-14)
            outline("model", [(365, 76), (633, 76), (633, 422), (365, 422)], 4)
            inset("portrait", 372, 83, 254, 332)
        else:
            outline("preview", [(4, 235), (636, 235), (636, 422), (4, 422)], 4)
            inset("blade", 11, 242, 618, 173)
    elif material.startswith("sabermenu_box"):
        height = box[3]
        if material.endswith("middle"):
            # MP expands this section for the second saber.
            end = {"fraction": 1}
            for i, x in enumerate((16, 203)):
                paths.append(ui.path("edge" + str(i), [(1.5*x, 0), (1.5*x, end)], closed=False,
                                     stroke=ui.stroke(ui.solid(ui.rgb("#7575ef")), 4)))
        else:
            for side in ("top", "bottom"):
                if material != "sabermenu_box" and not material.endswith(side):
                    continue
                points = [(16+187*i/32, 9+15*(2*i/32-1)**2) for i in range(33)]
                points = [(16, height/2 if material == "sabermenu_box" else height), *points,
                          (203, height/2 if material == "sabermenu_box" else height)]
                if side == "bottom":
                    points = [(x, height-y) for x, y in points]
                outline(side, points, 4, False)
    elif material.startswith("sabermenu_stylebox"):
        w = box[2]
        points = [(w, 5), (5, 5), (5, 35), (w, 35)]
        outline("stance", [(w-x, y) for x, y in points] if material.endswith("right") else points, 4, False)
    else:
        return None
    return ui.vector(name, {**rect(*box), "pointer-events": ui.keyword("none")}, paths)
