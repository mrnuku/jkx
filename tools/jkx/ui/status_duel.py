# Copyright (C) 2026 JKX
"""CG_DrawSpectator, follow, duel and upper-right leader panel."""
import build_retained_screens as ui
from remastered_hud_base import BOUND_TEXT, HudDocument, S, op, sel, u
from status_scores import name_runs
from status_target import _box, _group


def _health(doc, key, x, y):
    value = S(doc.number(key, -1))
    ratio = op("clamp", value, 0, 1)
    red = op("+", .5, op("*", .2, ratio))
    length = op("*", 62, ratio)
    children = []

    def rect(suffix, left, top, width, height, ink=None):
        ident = key + suffix
        props = _box(doc, ident, left, top, width, height)
        props["background-color"] = ui.colour([1, 1, 1, 1])
        if ink is not None:
            doc.bind(ident + ".ink", ident, "background-color", [ink, 0, 0, .7])
        children.append(ui.group(ident, props))

    # CG_DrawHealthBarRough keeps the empty part translucent, too.
    rect("top", x, y, 64, 1)
    rect("bottom", x, y + 7, 64, 1)
    rect("left", x, y + 1, 1, 6)
    rect("right", x + 63, y + 1, 1, 6)
    rect("fill", x + 1, y + 1, length, 6, red)
    rect("empty", op("+", x + 1, length), y + 1, op("-", 62, length), 6, op("*", red, .5))
    return _group(doc, key, children, op(">=", value, 0))


def document():
    doc = HudDocument("jkx.status_duel")
    academy = S(doc.boolean("academy"))
    scale = S(doc.number("hud.scale", 1))
    phase = S(doc.string("phase"))

    def icon(key, x, y, side):
        source = S(doc.string(key))
        props = _box(doc, key, x, y, side, side)
        props["display"] = ui.keyword("none")
        doc.show(key, op("!=", source, ""))
        doc.bind(key + ".art", key, "image", source)
        return ui.picture(key, "_white", props, fit="fill")

    def label(key, x, y, width, size, align="center"):
        props = _box(doc, key, x, y, width, 48)
        props.update(ui.typeface("lowpixel", u(15), u(15), [1, 1, 1, 1]))
        props.update({"text-align": ui.keyword(align), "white-space": ui.keyword("pre")})
        doc.bind(key + ".value", key, "text", S(doc.string(key)))
        for prop in ("font-size", "line-height"):
            doc.bind(key + "." + prop, key, prop, op("*", u(size), scale))
        return ui.label(key, BOUND_TEXT, props)

    def title(key, y, size, limit=16):
        group = name_runs(doc, key, 10, 0, 620, op("*", u(size), S(doc.number(key + "Scale", 1))),
                          centered=True, limit=limit)
        return ui.group(key + "Row", _box(doc, key + "Row", 0, y, 640, 480), [group])

    free = [icon("first", sel(academy, 70, 10), sel(academy, 368, 384), 64),
            icon("second", sel(academy, 516, 566), sel(academy, 368, 384), 64),
            icon("third", 516, 300.8, 64),
            _health(doc, "leftHealth", 70, 356), _health(doc, "rightHealth", 516, 356),
            label("leftScore", 90, 340, 140, 20, "left"), label("rightScore", 536, 340, 104, 20, "left"),
            title("versus", sel(op("&&", academy, S(doc.boolean("alone"))), 400, 420), 20, 48),
            label("join", 10, sel(academy, sel(S(doc.boolean("duel")), 50, 420), 440), 620, 20)]
    follow = [label("role", 10, 60, 620, 20), title("followed", 80, 40)]
    opponent = [icon("portrait", sel(S(doc.boolean("saber")), 568, 575), 0, 60),
                name_runs(doc, "rival", 450, 60, 180, op("*", u(15), S(doc.number("rivalScale", 1))), right=True),
                label("standing", 450, op("+", 60, S(doc.number("step", 15))), 180, 15, "right"),
                label("score", 510, 92, 120, 14, "right"), _health(doc, "health", 575, 107)]
    panel = ui.group("opponent", _box(doc, "opponent", 0, S(doc.number("top")), 640, 480), opponent)
    return doc.build(ui.group("duel-root", ui.FULL, [
        _group(doc, key, children, op("==", phase, key)) for key, children in
        (("spectator", free), ("following", follow), ("opposing", [panel]),
         ("announcement", [title("notice", S(doc.number("noticeY")), 20, 48)]))]))
