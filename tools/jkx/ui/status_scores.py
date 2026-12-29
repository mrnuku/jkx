# Copyright (C) 2026 JKX
"""CG_DrawOldScoreboard and CG_DrawClientScore on Raven's projected arena canvas."""
import build_retained_screens as ui
from remastered_hud_base import HudDocument, S, op, sel, u


WHITE = [1, 1, 1, 1]


def arena_score(doc, *, academy):
    """UI_RIGHT centers on the requested position in both games."""
    x = S(doc.number("scoreX", 490)) if academy else 640 - 124
    y = S(doc.number("scoreY", 460)) if academy else 480 - 23
    width = 125 if academy else 88
    text = S(doc.string("arenaScore"))
    layers = []
    for shift, color in ((1, [.15, .15, .15, 1]), (0, WHITE)):
        key = "score-shadow" if shift else "score-line"
        props = {**ui.absolute(0, 0, u(width), u(20)),
                 **ui.typeface("lowpixel", u(14), u(14), color),
                 "text-align": ui.keyword("center"), "white-space": ui.keyword("pre")}
        doc.bind(key + ".x", key, "left", op("*", u(1), op("+", x, shift - width / 2)))
        doc.bind(key + ".y", key, "top", op("*", u(1), op("+", y, shift)))
        doc.bind(key + ".text", key, "text", text)
        layers.append(ui.label(key, "#str_230007", props))
    return layers


def _bounds(x, y, width, height):
    return ui.absolute(ui.length(x * 100 / 640, "%"), u(y), ui.length(width * 100 / 640, "%"), u(height))


def _line(doc, key, box, size, face, align, shadow=False):
    x, y, width = box
    shift = 1 if shadow else 0
    props = {**_bounds(x + shift, y + shift, width, 40),
             **ui.typeface(face, u(20), u(20), [.15, .15, .15, 1] if shadow else WHITE),
             "text-align": ui.keyword(align), "white-space": ui.keyword("pre"),
             "overflow": ui.keyword("hidden"), "text-overflow": ui.keyword("ellipsis")}
    for prop in ("font-size", "line-height"):
        doc.bind(key + "." + prop, key, prop, size)
    return props


def name_runs(doc, prefix, x, y, width, size, *, centered=False, right=False, limit=16, face="lowpixel"):
    """Inline name colors share one measured row. Size and line height are in retained dp."""
    align = "center" if centered else "right" if right else "left"
    box = x, y, width
    count = S(doc.number(prefix + "runs"))
    key = prefix + "-name"
    shadow = key + "-shadow"
    back = _line(doc, shadow, box, size, face, align, True)
    doc.bind(shadow + ".text", shadow, "text", S(doc.string(prefix + "plain")))
    front = _line(doc, key, box, size, face, align)
    spans = []
    for i in range(limit):
        run = prefix + "run" + str(i)
        props = {"display": ui.keyword("none"), "white-space": ui.keyword("pre"), "color": ui.colour(WHITE)}
        spans.append(ui.label(run, "#str_230007", props))
        doc.bind(run + ".text", run, "text", S(doc.string(run)))
        doc.bind(run + ".ink", run, "color", [*[S(doc.number(run + axis)) for axis in "RGB"], 1])
        doc.show(run, op(">", count, i), "inline")
    group = prefix + "-runs"
    doc.show(group, op(">", count, 0))
    doc.bind(group + ".alpha", group, "opacity", S(doc.number(prefix + "fade", 1)))
    return ui.group(group, {**ui.FULL, "opacity": ui.number(1), "display": ui.keyword("none")},
                    [ui.label(shadow, "#str_230007", back), ui.group(key, front, spans)])


def _label(doc, key, box, size, face="lowpixel", *, field=None, centered=False):
    """CG_Text_Paint maps ITEM_TEXTSTYLE_OUTLINED to a single drop shadow."""
    layers = []
    for shadow in (True, False):
        name = key + ("-shadow" if shadow else "-label")
        props = _line(doc, name, box, size, face, "center" if centered else "left", shadow)
        doc.bind(name + ".text", name, "text", S(doc.string(field or key)))
        layers.append(ui.label(name, "#str_230007", props))
    return layers


def _markers(doc, row, academy, scale):
    key = row + "badge"
    size = S(doc.number(row + "size"))
    image = S(doc.string(row + "image"))
    props = {**_bounds(32, 0, 25, 25), "display": ui.keyword("none")}
    doc.bind(key + ".icon", key, "image", image)
    doc.bind(key + ".w", key, "width", op("*", size, 100 / 640))
    doc.bind(key + ".h", key, "height", op("*", size, u(1)))
    doc.show(key, op("!=", image, ""))
    layers = [ui.picture(key, "_white", props, fit="fill")]
    for part, x, w, h in (("pole", 81, 2, 13), ("flag", 83, 9, 6)):
        name = row + part
        layers.append(ui.group(name, {**_bounds(x, 3, w, h), "display": ui.keyword("none"),
                                      "background-color": ui.colour(WHITE)}))
        doc.show(name, S(doc.boolean(row + "neutral")))
    ready = row + "ready"
    caption = _label(doc, ready, (0, 2, 47), op("*", u(14), scale), field="ready")
    layers.append(ui.group(ready, {**ui.FULL, "left": ui.length(0, "%"), "display": ui.keyword("none")}, caption))
    doc.bind(ready + ".x", ready, "left", sel(academy, 51 * 100 / 640, 36 * 100 / 640))
    doc.show(ready, S(doc.boolean(ready)))
    return layers


def _row(doc, index, line, rank, academy, scale):
    row = f"row{index}_"
    # CG_DrawTeamBackground leaves the other two channels at 20%.
    band = row + "band"
    red, count = S(doc.boolean(row + "red")), S(doc.number(row + "teamRows"))
    layers = [ui.group(band, {**_bounds(95, -8, 450, 25), "background-color": ui.colour(WHITE),
                              "display": ui.keyword("none")})]
    doc.show(band, op(">", count, 0))
    doc.bind(band + ".tint", band, "background-color", [sel(red, 1, .2), .2, sel(red, .2, 1), .33])
    doc.bind(band + ".size", band, "height",
             op("*", u(1), op("+", op("*", count, line), sel(op("==", line, 25), 8, 16))))

    mine = row + "local"
    layers.append(ui.group(mine, {**_bounds(95, 2, 450, 25), "background-color": ui.colour(WHITE),
                                  "display": ui.keyword("none")}))
    doc.show(mine, S(doc.boolean(mine)))
    doc.bind(mine + ".size", mine, "height", op("*", u(1), line))
    first, second, third = (op("==", rank, n) for n in range(3))
    doc.bind(mine + ".tint", mine, "background-color",
             [sel(first, 0, .7), sel(first, 0, sel(second, 0, .7)), sel(second, 0, sel(third, 0, .7)), .7])
    layers.extend(_markers(doc, row, academy, scale))
    size = op("*", u(18), scale)
    layers.append(name_runs(doc, row, 100, 0, 236, size))
    for field, x, width in (("score", 342, 64), ("ping", 408, 64), ("time", 474, 66)):
        cell = op("*", u(1), S(doc.number(row + "scoreSize", 18))) if field == "score" else size
        layers.extend(_label(doc, row + field, (x, 0, width), cell, "profont"))
    doc.bind(row + ".y", row, "top", op("*", u(1), S(doc.number(row + "y"))))
    doc.show(row, op(">", S("shown"), index))
    return ui.group(row, {**ui.FULL, "display": ui.keyword("none")}, layers)


def document():
    doc = HudDocument("jkx.status_scores")
    academy = S(doc.boolean("academy"))
    line, rank = S(doc.number("line", 25)), S(doc.number("rank", -1))
    doc.number("shown")
    # The classic board holds its original 25/15 unit line spacing. Do
    # not let enlarged labels overlap the next entry or column.
    scale = op("min", 1, S(doc.number("hud.scale", 1)))
    size = op("*", u(20), scale)
    layers = [name_runs(doc, "title", 10, 40, 620, size, centered=True)]
    layers.extend(_label(doc, "summary", (10, 60, 620), size, centered=True))
    layers.append(ui.picture("header", "_white", _bounds(60, 81, 520, 40), fit="fill"))
    doc.bind("header.art", "header", "image",
             sel(academy, "q4-decl/jk3/hud/player/menu_buttonback", "q4-decl/jk2/hud/player/menu_buttonback"))
    for field, x, width in (("headingName", 100, 235), ("score", 342, 64), ("ping", 408, 64), ("time", 474, 66)):
        layers.extend(_label(doc, field, (x, 86, width), size))
    # CG_DrawOldScoreboard reserves one additional local entry after the
    # visible 12 normal or 19 compact rows when scrolling hides the player.
    row_scale = op("*", scale, sel(op("==", line, 25), 1, .75))
    layers.extend(_row(doc, index, line, rank, academy, row_scale) for index in range(20))
    return doc.build(ui.group("scores", {**ui.FULL, "pointer-events": ui.keyword("none")}, layers))
