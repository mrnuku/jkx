# Copyright (C) 2026 JKX
"""CG_DrawTeamOverlay, CG_DrawMiniScoreboard, match clocks and CTF possession."""
import build_retained_screens as ui
from panels import rect
from remastered_hud_base import BOUND_TEXT, HudDocument, NOT, S, anchor, op, sel, u
from status_scores import name_runs
from status_target import _box, _group


def _text(doc, key, box, size, face="profont", align="left"):
    props = _box(doc, key, *box)
    props.update(ui.typeface(face, u(8), u(8), [1, 1, 1, 1]))
    props.update({"white-space": ui.keyword("pre"), "overflow": ui.keyword("hidden"),
                  "text-align": ui.keyword(align)})
    for prop in ("font-size", "line-height"):
        doc.bind(key + "." + prop, key, prop, op("*", u(1), size))
    return props


def _column(doc, key, x, width, step):
    # Both versions use unshadowed TINYCHAR text. The game has already
    # limited the number of visible letters, ignoring color escapes.
    props = _text(doc, key, (x, 0, width, step), step)
    spans = []
    count = S(doc.number(key + "runs"))
    for i in range(16):
        run = key + "run" + str(i)
        style = {"display": ui.keyword("none"), "white-space": ui.keyword("pre"),
                 "color": ui.colour([1, 1, 1, 1])}
        spans.append(ui.label(run, BOUND_TEXT, style))
        doc.bind(run + ".text", run, "text", S(doc.string(run)))
        doc.bind(run + ".ink", run, "color", [*[S(doc.number(run + axis)) for axis in "RGB"], 1])
        doc.show(run, op(">", count, i), "inline")
    return ui.group(key, props, spans)


def _overlay(doc, top, academy):
    count, left, step, cell, names, locations = (S(doc.number(key)) for key in
                                              ("rows", "left", "step", "cell", "names", "locations"))
    bar = _box(doc, "bar", left, top, op("-", 640, left), op("*", step, count))
    bar["image-color"] = ui.colour([1, 0, 0, .33])
    red = S(doc.boolean("red"))
    doc.bind("bar.tint", "bar", "image-color", [sel(red, 1, 0), 0, sel(red, 0, 1), .33])
    doc.bind("bar.image", "bar", "image",
             sel(academy, "q4-decl/jk3/classic/colorbar", "q4-decl/jk2/classic/colorbar"))
    layers = [ui.picture("bar", "_white", bar, fit="fill")]
    player_x = op("+", left, cell)
    player_width = op("*", names, cell)
    location_x = op("+", op("+", player_x, player_width), cell)
    location_width = op("*", locations, cell)
    # Seven visible columns for the two values and weapon, plus one margin.
    stats = op("-", 640, op("*", 8, cell))
    for i in range(8):
        row = f"mate{i}_"
        children = [_column(doc, row + "player", player_x, player_width, step),
                    _column(doc, row + "location", location_x, location_width, step)]
        tint = [*[S(doc.number(row + axis)) for axis in "RGB"], 1]
        for field, offset in (("health", 0), ("armor", 4)):
            key = row + field
            x = op("+", stats, op("*", offset, cell))
            props = _text(doc, key, (x, 0, op("*", 3, cell), step), step, align="right")
            doc.bind(key + ".value", key, "text", S(doc.string(key)))
            doc.bind(key + ".ink", key, "color", tint)
            children.append(ui.label(key, BOUND_TEXT, props))
        items = S(doc.number(row + "items"))
        for j in range(-1, 6):
            key = row + ("weapon" if j < 0 else f"power{j}")
            x = op("+", stats, op("*", 3, cell)) if j < 0 else op("-", left, op("*", j, cell))
            props = _box(doc, key, x, 0, cell, step)
            props["display"] = ui.keyword("none")
            image = S(doc.string(key))
            doc.bind(key + ".image", key, "image", image)
            doc.show(key, op("!=", image, "") if j < 0 else op(">", items, j))
            children.append(ui.picture(key, "_white", props, fit="fill"))
        group = _group(doc, row, children, op(">", count, i))
        doc.bind(row + ".y", row, "top", op("*", u(1), op("+", top, op("*", i, step))))
        layers.append(group)
    return layers


def _timer(doc, top, academy):
    size = S(doc.number("clockSize"))
    props = _text(doc, "elapsed", (315, top, 320, size), size, "lowpixel", "right")
    doc.bind("elapsed.value", "elapsed", "text", S(doc.string("elapsed")))
    layers = [_group(doc, "academy-time", [ui.label("elapsed", BOUND_TEXT, props)], academy)]
    cells = []
    # CG_DrawBigString advances in full squares even at the colon.
    for i in range(8):
        field = f"clock{i}"
        for shadow in (True, False):
            key = field + ("-shadow" if shadow else "-letter")
            shift = 2 if shadow else 0
            x = op("-", 635 + shift, op("*", i + 1, size))
            props = _text(doc, key, (x, op("+", top, shift), size, size), size, "lowpixel", "center")
            if shadow:
                props["color"] = ui.colour([0, 0, 0, 1])
            doc.bind(key + ".value", key, "text", S(doc.string(field)))
            cells.append(ui.label(key, BOUND_TEXT, props))
    layers.append(_group(doc, "outcast-time", cells, NOT(academy)))
    return layers


def document():
    doc = HudDocument("jkx.status_team")
    doc.number("hud.left")
    doc.number("hud.bottom")
    doc.number("hud.scale", 1)
    phase, top, academy = S(doc.string("phase")), S(doc.number("top")), S(doc.boolean("academy"))
    flags = []
    for key in ("held", "lost"):
        props = {**rect(0, 0, 32, 32), "display": ui.keyword("none")}
        image = S(doc.string(key))
        doc.bind(key + ".image", key, "image", image)
        doc.show(key, op("!=", image, ""))
        for axis, prop in (("X", "left"), ("Y", "top")):
            doc.bind(key + "." + prop, key, prop, op("*", u(1), S(doc.number(key + axis))))
        flags.append(ui.picture(key, "_white", props, fit="fill"))
    points = name_runs(doc, "points", 330, 0, 300, op("*", u(20), S(doc.number("pointsScale", 1))), right=True)
    doc.bind("points.y", points["id"], "top", op("*", u(1), top))
    layers = [_group(doc, page, content, op("==", phase, page)) for page, content in (
        ("flags", [anchor(doc, "bl", flags)]), ("overlay", _overlay(doc, top, academy)),
        ("timer", _timer(doc, top, academy)), ("summary", [points]))]
    return doc.build(ui.group("team", {**ui.FULL, "pointer-events": ui.keyword("none")}, layers))
