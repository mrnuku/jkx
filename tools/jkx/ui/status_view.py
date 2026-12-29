# Copyright (C) 2026 JKX
"""Screen-space Jedi effects follow the projected view, independently of HUD scale."""

from math import cos, radians, sin

import build_retained_screens as ui
from panels import rect
from remastered_hud_base import HudDocument, S, op, sel, u


def _screen(doc, children):
    # The original projection maps 640 x 480 to the whole view. Apply
    # aspect correction after rotating the rocket segments in that space.
    width = S(doc.number("hud.width", 960))
    frame = rect(0, 0, 640, 480)
    frame["transform"] = ui.transform()
    doc.bind("projection.scale", "projection", "transform",
             [op("-", op("*", width, .5), 480), 0, op("/", width, 960), 1, 0])
    return doc.build(ui.group("screen", ui.FULL, [ui.group("projection", frame, children)]))


def _position(doc, name, x, y, rx, ry):
    for prop, value in (("left", op("-", x, rx)), ("top", op("-", y, ry)),
                        ("width", op("*", 2, rx)), ("height", op("*", 2, ry))):
        doc.bind(name + "." + prop, name, prop, op("*", u(1), value))


def damage():
    doc = HudDocument("jkx.status_blob")
    sprite = ui.picture("impact", "", rect(0, 0, 1, 1), fit="fill")
    sprite["properties"]["image-color"] = ui.colour([1, 1, 1, 1])
    doc.bind("impact.shader", "impact", "image", S(doc.string("blob")))
    doc.bind("impact.rgb", "impact", "image-color", [S(doc.number(c)) for c in ("red", "green", "blue")] + [1])
    _position(doc, "impact", *(S(doc.number(c)) for c in ("x", "y", "radiusX", "radiusY")))
    return _screen(doc, [sprite])


def flash():
    # Keep the additive combat materials and their stages. The white
    # flash covers the current view only, excluding any view border.
    doc = HudDocument("jkx.status_flash")
    clash = S(doc.boolean("clash"))
    burst = ui.picture("burst", "q4-decl/jkx/effects/white_flash", rect(0, 0, 1, 1), fit="fill")
    glow = ui.picture("glow", "q4-decl/jkx/saber/clash_flash", rect(0, 0, 1, 1), fit="fill")
    for node in (burst, glow):
        node["properties"]["display"] = ui.keyword("none")
    burst["properties"]["image-color"] = ui.colour([1, 1, 1, 1])
    glow["properties"]["image-color"] = ui.colour([.8, .8, .8, 1])
    doc.show("burst", op("!", clash))
    doc.show("glow", clash)
    doc.bind("burst.rgb", "burst", "image-color", [S(doc.number(c)) for c in ("red", "green", "blue")] + [1])
    for prop in ("left", "top", "width", "height"):
        doc.bind("burst." + prop, "burst", prop, op("*", u(1), S(doc.number(prop))))
    radius = op("*", .5, S(doc.number("size")))
    _position(doc, "glow", S(doc.number("x")), S(doc.number("y")), radius, radius)
    return _screen(doc, [burst, glow])


def lock():
    doc = HudDocument("jkx.status_lock")
    radius = S(doc.number("size"))
    x = S(doc.number("x"))
    y = op("-", S(doc.number("bottom")), radius)
    count = S(doc.number("count"))
    # CG_DrawRotatePic pivots on the upper right corner. Construct the
    # sectors about that common point before stretching to the viewport.
    layers = []
    def point(r, degrees):
        a = radians(degrees)
        return (64 - r * cos(a), 64 + r * sin(a))

    props = {**ui.absolute(0, 0, 128, 128), "display": ui.keyword("none")}
    for i in range(8):
        name = f"ring{i}"
        edge = [point(64, 45 - 45 * i + j * 2.5) for j in range(19)]
        sector = ui.path("sector", [(64, 64), *edge], fill=ui.solid([1, 0, 0, .2 + .1 * i]), blend="additive")
        doc.show(name, op(">", count, i))
        layers.append(ui.vector(name, dict(props), [sector]))
    # The lock circle has a bright two-pixel core and feathered edges.
    circle = [point(58, i * 3) for i in range(120)]
    rings = [ui.path(f"rim{i}", circle, stroke=ui.stroke(ui.solid([1, 1, 1, a]), w), blend="additive")
             for i, (w, a) in enumerate(((6, .13), (4, .37), (2, .42)))]
    layers.append(ui.vector("locked", {**props, "opacity": ui.number(1)}, rings))
    doc.show("locked", op(">=", count, 8))
    doc.bind("locked.pulse", "locked", "opacity", S(doc.number("pulse")))
    bank = ui.group("target", {**ui.absolute(0, 0, 128, 128), "transform": ui.transform()}, layers)
    doc.bind("target.x", "target", "left", op("-", op("*", u(1), x), 64))
    doc.bind("target.y", "target", "top", op("-", op("*", u(1), y), 64))
    scale = op("*", u(1) / 64, radius)
    doc.bind("target.size", "target", "transform", [0, 0, scale, scale, 0])
    return _screen(doc, [bank])


def tint():
    doc = HudDocument("jkx.status_tint")
    red = S(doc.number("red"))
    grey = sel(op("<", red, .7), .2, 0)
    layers = []
    for name, rgb in (("rage", [red, grey, grey]), ("absorb", [0, 0, .7]),
                      ("protect", [0, .7, 0]), ("ysalamiri", [.7, .7, 0])):
        alpha = S(doc.number(name))
        doc.show(name, op(">", alpha, 0))
        doc.bind(name + ".tint", name, "background-color", rgb + [alpha if name == "rage" else op("*", .5, alpha)])
        layers.append(ui.group(name, {**ui.FULL, "display": ui.keyword("none"),
                                      "background-color": ui.colour([0, 0, 0, 0])}))
    return doc.build(ui.group("screen", ui.FULL, layers))
