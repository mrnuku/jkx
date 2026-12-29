# Copyright (C) 2026 JKX
"""CG_DrawZoomMask, in the retail 640 by 480 view."""
import math

import build_retained_screens as ui
from panels import rect
from remastered_hud_base import AND, NOT, HudDocument, S, op, sel, transform_value, u


def _show(doc, node, condition):
    node["properties"]["display"] = ui.keyword("none")
    doc.show(node["id"], condition)
    return node


def _box(key, box, tint):
    return ui.group(key, {**rect(*box), "background-color": ui.colour(tint)})


def _art(doc, key, box, leaf, outcast=None):
    jo = outcast or "jk2/classic/" + leaf
    doc.bind(key + ".art", key, "image", sel(S("academy"), "q4-decl/jk3/classic/" + leaf, "q4-decl/" + jo))
    return ui.picture(key, "", rect(*box), fit="fill")


def _shape(doc, key, box, points, tint, light=1, angle=0):
    props = {**rect(*box), "transform": transform_value(deg=angle), "opacity": ui.number(1)}
    doc.bind(key + ".light", key, "opacity", light)
    path = ui.path("face", [(u(x), u(y)) for x, y in points], fill=ui.solid(tint), blend="additive")
    return ui.vector(key, props, [path])


def _ring(doc, key, x):
    # The orange indicator has a feathered rim around a dark centre.
    paths = []
    for i, (radius, width, gain) in enumerate(((4.5, 6, .18), (4.5, 4, .38), (4.5, 2, .44))):
        points = [(u(8 + radius * math.cos(a * math.pi / 12)), u(8 + radius * math.sin(a * math.pi / 12)))
                  for a in range(24)]
        edge = ui.stroke(ui.solid([gain, .38 * gain, .18 * gain, 1]), u(width))
        paths.append(ui.path("rim" + str(i), points, stroke=edge, blend="additive"))
    doc.bind(key + ".pulse", key, "opacity", S("indicator"))
    return _show(doc, ui.vector(key, {**rect(x, 94, 16, 16), "opacity": ui.number(1)}, paths), S("power"))


def _battery(doc, key, binocular):
    # SP binoculars draw the fill over the mask. Goggles draw it below.
    x, y, w, h = (60, 394.5, 141, 5) if binocular else (247, 362.5, 143, 6)
    bar = _box(key, (x, y, 0, h), [0, 0, 0, 0])
    red = sel(S("batteryBlink"), 0, 1)
    doc.bind(key + ".fill", key, "width", op("*", u(w), S("battery")))
    doc.bind(key + ".tint", key, "background-color", [red, op("*", S("battery"), red), 0, .2 if binocular else .4])
    return _show(doc, bar, AND(S("power"), NOT(S("arena"))) if binocular else S("power"))


def _scope(doc):
    # Keep the circular scope at 4:3 and cover the excess width on each side.
    black = [0, 0, 0, 1]
    layers = [_box("left-guard", (-2048, 0, 2048, 480), black),
              _box("right-guard", (640, 0, 2048, 480), black),
              _art(doc, "scope-base", (0, 0, 640, 480), "cropcircle2")]
    dial = _art(doc, "scope-dial", (0, 0, 640, 480), "cropcircle")
    dial["properties"].update({"transform": ui.transform(), "opacity": ui.number(1)})
    doc.bind("scope.turn", "scope-dial", "transform", [0, 0, 1, 1, op("-", 0, S("level"))])
    doc.bind("scope.pulse", "scope-dial", "opacity",
             sel(op(">=", S("level"), 99), op("+", .7, op("*", .3, S("pulse"))), 1))
    layers.append(dial)

    ammo = S(doc.number("ammo"))
    blink = AND(op("<", ammo, .15), S(doc.boolean("blink")))
    red = op("min", 1, op("*", 2, op("-", 1, ammo)))
    green = op("min", 1, op("*", 1.5, ammo))
    ticks = []
    for i in range(20):
        angle = 18.5 + 3 * i
        a = (angle + 90) / 57.296
        box = (314 + 190 * math.sin(a), 228 + 190 * math.cos(a), 12, 24)
        # Additive channels give the original red-to-yellow-to-green tint.
        for channel, tint, level in (("red", [1, 0, 0, 1], red), ("green", [0, 1, 0, 1], green)):
            key = f"tick-{i}-{channel}"
            tick = _shape(doc, key, box, [(2, 1.5), (10, 1.5), (9.5, 22.5), (2.5, 22.5)], tint, level, 90 - angle)
            ticks.append(_show(doc, tick, op(">=", op("*", ammo, 58), i * 3)))
    layers.append(_show(doc, ui.group("ticks", dict(ui.FULL), ticks), AND(S(doc.boolean("reserve")), NOT(blink))))

    # Clip the rising end of the charge arc without scaling the gradient.
    charge = S(doc.number("charge"))
    clip = {**rect(257, 435, 0, 34), "overflow": ui.keyword("hidden")}
    doc.bind("charge.fill", "charge-clip", "width", op("*", u(134), charge))
    # Both titles share the same 128 by 32 mask and straight alpha.
    outline = [(0, 13), (3, 3), (16, 6), (32, 8.5), (48, 9.5), (64, 10.4),
               (80, 9.5), (96, 7.6), (112, 3.8), (123, 0), (128, 9),
               (112, 14), (96, 18), (80, 20.5), (64, 22), (48, 21.7),
               (32, 20), (16, 17)]
    stops = [(0, 5), (16, 32), (32, 77), (64, 159), (96, 238), (112, 255), (128, 255)]
    fill = ui.linear((0, 0), ({"fraction": 1}, 0),
                     [(x / 128, ui.rgb("#d91818", alpha / 255)) for x, alpha in stops])
    points = [({"fraction": x / 128}, {"fraction": y / 32}) for x, y in outline]
    art = ui.vector("charge-glow", rect(0, 0, 134, 34), [ui.path("arc", points, fill=fill)])
    layers.append(_show(doc, ui.group("charge-clip", clip, [art]), op(">", charge, 0)))
    return layers


def _binoculars(doc):
    power, sp = S("power"), NOT(S("arena"))
    window = _art(doc, "window", (34, 48, 570, 362), "zoomwindow")
    layers = [_show(doc, window, power), _box("compass-back", (212, 367, 200, 40), [0, 0, 0, 1])]
    ink = [.2, .4, .2, .3]
    bearings = []
    for i in range(4):
        key = f"bearing{i}"
        text = S(doc.string(key))
        props = {**rect(0, 0, 66, 14), **ui.typeface("lowpixel", u(14), u(14), ink),
                 "transform": ui.transform(sx=2), "text-align": ui.keyword("center")}
        digits = ui.label(key + "-digits", "#str_230007", props)
        doc.bind(key + ".text", key + "-digits", "text", text)
        doc.bind(key + ".scroll", key, "left",
                 op("+", u(55 + i * 100), op("*", u(10), S(doc.number("bearingOffset")))))
        mark = _box(key + "-mark", (80, 2, 6, 6), ink)
        bearings.append(_show(doc, ui.group(key, rect(0, 374, 86, 14), [digits, mark]), op("!=", text, "")))
    bearings.append(_art(doc, "compass-scan", (212, 367, 200, 28), "zoomnumoverlay"))
    layers.append(_show(doc, ui.group("compass", dict(ui.FULL), bearings), power))
    layers.append(_show(doc, _box("bin-back", (50, 389, 161, 16), [.15, .15, .15, 1]), sp))
    layers.extend([_ring(doc, "bin-ring", 82), _art(doc, "mask-bin", (0, 0, 640, 480), "binmask")])
    arrow = []
    for name, tint in (("red", [.43, 0, 0, 1]), ("green", [0, .50, 0, 1]), ("blue", [0, 0, .43, 1])):
        arrow.append(_shape(doc, "zoom-" + name, (0, 0, 16, 16), [(2, 1), (13.5, 8), (2, 14)],
                            tint, S(doc.number(name))))
    doc.bind("zoom.level", "zoom-arrow", "top", op("*", u(1), op("-", 282, S("level"))))
    layers.append(_show(doc, ui.group("zoom-arrow", rect(4, 282, 16, 16), arrow), power))
    tri = _shape(doc, "heading", (307, 40, 26, 30), [(5.7, 2), (21.5, 26), (5.7, 26)], [.94, 0, 0, 1],
                 sel(power, S("red"), .15))
    flipped = S(doc.boolean("flipped"))
    doc.bind("heading.flip", "heading", "transform",
             [sel(flipped, u(-3), 0), sel(flipped, u(-10), 0), 1, 1, sel(flipped, 180, 0)])
    layers.extend([tri, _battery(doc, "bin-battery", True)])
    return layers


def _goggles(doc):
    power = S("power")
    layers = [_show(doc, ui.picture("amplify", "q4-decl/jk2/goggles/window", rect(34, 29, 580, 410), fit="fill"), power)]
    side = _art(doc, "meter-scroll", (570, 140, 12, 160), "side_bit")
    layers.append(_show(doc, side, S(doc.boolean("side"))))
    # zoom.shader uses identity intensity for the light meter and needle.
    edge = ui.stroke(ui.solid([.23, .23, .23, 1]), u(.65))
    outlines = [ui.path("rail" + str(i), [(u(3), u(y + direction * 2)), (u(3), u(y)), (u(19), u(y)),
                                        (u(19), u(y + direction * 2))], closed=False, stroke=edge, blend="additive")
                for i, (y, direction) in enumerate(((1, 1), (7, -1)))]
    bracket = ui.vector("bracket", rect(565, 220, 22, 8), outlines)
    needle = _shape(doc, "needle", (558, 220, 14, 5), [(3.5, 0), (10, 2.5), (3.5, 5)], [.5, .5, .5, 1])
    for node, name, key in ((bracket, "bracket", "light"), (needle, "arrow", "needle")):
        doc.bind(key + ".level", node["id"], "top", op("*", u(1), op("+", 220, S(doc.number(key)))))
        layers.append(_show(doc, node, AND(power, NOT(S("arena")), S(doc.boolean(name)))))
    layers.extend([_box("amp-back", (236, 357, 164, 16), [.15, .15, .15, 1]), _battery(doc, "amp-battery", False),
                   _ring(doc, "amp-ring", 65)])
    mask = _art(doc, "mask-amp", (0, 0, 640, 480), "amp_mask", "jk2/goggles/mask")
    layers.append(_show(doc, mask, S(doc.boolean("mask"))))
    return layers


def document():
    doc = HudDocument("jkx.status_optics")
    for key in ("academy", "arena", "power", "batteryBlink"):
        doc.boolean(key)
    for key in ("level", "battery", "pulse", "indicator"):
        doc.number(key)
    doc.number("hud.scale", 1)
    doc.number("hud.height", 720)
    stretch = op("/", S(doc.number("hud.width", 960)), 960)
    optic = S(doc.string("optic"))
    pages = []
    for mode, build in (("binoculars", _binoculars), ("goggles", _goggles), ("disruptor", _scope)):
        props = {**ui.absolute(left=ui.length(50, "%"), top=0, width=960, height=720),
                 "margin-left": ui.length(-480), "transform": ui.transform(), "pointer-events": ui.keyword("none")}
        scale = op("min", 1, stretch) if mode == "disruptor" else stretch
        doc.bind(mode + ".width", mode, "transform", [0, 0, scale, 1, 0])
        pages.append(_show(doc, ui.group(mode, props, build(doc)), op("==", optic, mode)))
    return doc.build(ui.group("optics-root", ui.FULL, pages))
