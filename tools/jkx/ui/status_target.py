# Copyright (C) 2026 JKX
"""Projected reticles and target feedback on Raven's 640 by 480 view."""
import build_retained_screens as ui
from remastered_hud_base import HudDocument, S, op, sel, u


def _box(doc, key, x, y, width, height):
    props = {"position": ui.keyword("absolute")}
    for prop, value, extent in (("left", x, 640), ("top", y, 480), ("width", width, 640), ("height", height, 480)):
        if isinstance(value, (int, float)):
            props[prop] = ui.length(value * 100 / extent, "%")
        else:
            props[prop] = ui.length(0, "%")
            doc.bind(key + "." + prop, key, prop, op("*", value, 100 / extent))
    return props


def _group(doc, key, children, condition):
    doc.show(key, condition)
    return ui.group(key, {**ui.FULL, "display": ui.keyword("none")}, children)


def _meter(doc, key, x, y, fill, shown, side=1, edge=1, team=-1, timer=False):
    # CG_DrawRect scales its two axes separately in multiplayer. Force
    # Sight in campaign always uses one virtual unit for either axis.
    w, h = (10, 50) if timer else (50, 5)
    black = [0, 0, 0, 1]
    parts = []

    def rect(suffix, left, top, width, height, color):
        name = key + "-" + suffix
        props = _box(doc, name, left, top, width, height)
        props["background-color"] = ui.colour(black)
        if color != black:
            doc.bind(name + ".color", name, "background-color", color)
        parts.append(ui.group(name, props))

    rect("top", x, y, w, edge, black)
    rect("bottom", x, op("+", y, op("-", h, edge)), w, edge, black)
    rect("left", x, y, side, h, black)
    rect("right", op("+", x, op("-", w, side)), y, side, h, black)
    length = op("max", 0, op("-", fill, 1))
    if timer:
        rect("fill", x + 1, op("-", y + 51, fill), 8, length, [1, 1, 0, 1])
        rect("tail", x + 1, y + 1, 8, op("-", 50, fill), [.5, .5, .5, .1])
    else:
        color = [sel(op(">", team, 0), 0, 1), sel(op("<", team, 0), 0, 1), 0, .4]
        rect("fill", op("+", x, 1), op("+", y, 1), length, 4, color)
        rect("tail", op("+", x, fill), op("+", y, 1), op("max", 0, op("-", 49, fill)), 4, [.5, .5, .5, .4])
    return _group(doc, key, parts, shown)


def sight_document():
    # CG_DrawHealthBars projects at most 32 actors. Keep these out of the
    # regular reticle document so the inactive power costs no layout work.
    doc = HudDocument("jkx.status_sight")
    count = S(doc.number("actors"))
    rows = []
    for i in range(32):
        key = f"actor{i}"
        x, y, fill = (S(doc.number(key + field)) for field in ("X", "Y", "Fill"))
        rows.append(_meter(doc, key, x, y, fill, op(">", count, i)))
    return doc.build(ui.group("sight", {**ui.FULL, "pointer-events": ui.keyword("none")}, rows))


def _names(doc):
    # JK2 permits inline colors. JK3 passes one cleaned team-colored name.
    count = S(doc.number("runs"))
    alpha = S(doc.number("fade"))
    size = op("*", u(15), S(doc.number("nameScale", 1)))
    children = []
    for shadow in (True, False):
        name = "shadow" if shadow else "label"
        shift = u(1) if shadow else 0
        props = {**ui.absolute(left=ui.length(0, "%"), top=u(170) + shift, width=ui.length(100, "%"), height=60),
                 "text-align": ui.keyword("center"), "margin-left": ui.length(shift), "margin-top": ui.length(0),
                 "white-space": ui.keyword("pre")}
        doc.bind(name + ".offset", name, "margin-top", op("*", -.5, size))
        runs = []
        for i in range(16):
            run = f"run{i}"
            key = name + str(i)
            style = {**ui.typeface("lowpixel", u(15), u(15), [1, 1, 1, 1]),
                     "display": ui.keyword("none"), "white-space": ui.keyword("pre")}
            ink = [.15] * 3 if shadow else [S(doc.number(run + axis)) for axis in "RGB"]
            doc.bind(key + ".tint", key, "color", [*ink, alpha])
            doc.bind(key + ".text", key, "text", S(doc.string(run)))
            for prop in ("font-size", "line-height"):
                doc.bind(key + "." + prop, key, prop, size)
            doc.show(key, op(">", count, i), "inline")
            runs.append(ui.label(key, "#str_230007", style))
        children.append(ui.group(name, props, runs))
    return _group(doc, "player", children, op(">", count, 0))


def document():
    doc = HudDocument("jkx.status_target")
    x, y, w, h = (S(doc.number(field)) for field in ("x", "y", "width", "height"))
    light = S(doc.number("light"))
    layers = [_names(doc)]
    for key, factor in (("reticle", 1), ("swirl", 2)):
        source = S(doc.string(key))
        props = _box(doc, key, op("-", x, op("*", factor * .5, w)), op("-", y, op("*", factor * .5, h)),
                     op("*", factor, w), op("*", factor, h))
        props.update({"image-color": ui.colour([1, 1, 1, 1]), "display": ui.keyword("none")})
        tint = [light, light, light, 1] if factor == 2 else [S(doc.number(axis)) for axis in "RGBA"]
        doc.bind(key + ".tint", key, "image-color", tint)
        doc.bind(key + ".image", key, "image", source)
        doc.show(key, op("!=", source, ""))
        layers.append(ui.picture(key, "_white", props, fit="fill"))

    side, edge = S(doc.number("side")), S(doc.number("edge"))
    left = op("-", x, 25)
    top = op("+", op("+", y, op("*", h, .5)), 8)
    for key, offset, team in (("health", 0, 1), ("ammo", 7, 0), ("target", S(doc.number("offset")), S(doc.number("team")))):
        fill = S(doc.number(key, -1))
        layers.append(_meter(doc, key, left, op("+", top, offset), fill, op(">=", fill, 0), side, edge, team))
    # Released Academy anchors the bar above the right meter. OpenJK
    # subsequently moved this towards the bottom edge.
    timer = S(doc.number("timer"))
    layers.append(_meter(doc, "timer", 577, 334, timer, op(">", timer, 0), side, edge, timer=True))
    return doc.build(ui.group("view", {**ui.FULL, "pointer-events": ui.keyword("none")}, layers))
