# Copyright (C) 2026 JKX
"""Academy datapad layers around the live 3D Moves demonstration."""
import build_retained_screens as ui
from panels import rect
from remastered_hud_base import AND, OR, HudDocument, S, anchor, op, sel, u


CLASSIC = "q4-decl/jk3/classic/"


def _show(doc, node, condition):
    node["properties"]["display"] = ui.keyword("none")
    doc.show(node["id"], condition)
    return node


def _bounds(doc, ident):
    # All panel and hit regions come from the converted menu definition.
    return [op("*", u(1), S(doc.number(f"{ident}{i}"))) for i in range(4)]


def _place(doc, node, bounds, edge=0):
    for prop, value in zip(("left", "top", "width", "height"), bounds, strict=True):
        if prop in ("width", "height") and edge:
            value = op("max", 0, op("-", value, op("*", edge, 2)))
        doc.bind(node["id"] + "." + prop, node["id"], prop, value)
    return node


def _moves(doc):
    blue = [0, 0, .6, 1]
    layers = []
    for key in ("typeTitle", "typeBox", "listTitle", "characterBox", "listBox"):
        bounds = _bounds(doc, key)
        props = rect(0, 0, 1, 1)
        edge = 0
        if key.endswith("Title"):
            props["background-color"] = ui.colour(blue)
        else:
            edge = op("*", u(1), S(doc.number(key + "Edge")))
            for side in ("left", "right", "top", "bottom"):
                name = "border-" + side
                props[name + "-width"] = ui.length(0)
                props[name + "-color"] = ui.colour(blue)
                doc.bind(key + "." + name, key, name + "-width", edge)
                if key == "listBox":
                    bright = S(doc.boolean("listFocus"))
                    ink = [sel(bright, 1, c) for c in (0, 0, .8, 1)]
                    doc.bind(key + "." + name + ".ink", key, name + "-color", ink)
        if key == "listBox":
            props["background-color"] = ui.colour([0, 0, .5, .25])
        layers.append(_place(doc, ui.group(key, props), bounds, edge))

    # Item_ListBox_Paint leaves the scrollbar and outside border untouched.
    left, top, width, _ = _bounds(doc, "listBox")
    row = S(doc.number("row", -1))
    height = op("*", u(1), S(doc.number("rowHeight", 16)))
    scroll = op("*", u(1), S(doc.number("scrollWidth", 16)))
    fill = ui.group("selection", {**rect(0, 0, 1, 1), "background-color": ui.colour([.5, .5, .5, .5])})
    # Bindings also run before the first Moves selection supplies list bounds.
    column = op("max", 0, op("-", width, op("+", scroll, u(4))))
    _place(doc, fill, (op("+", left, u(3)), op("+", top, op("+", u(3), op("*", height, row))),
                       column, op("+", height, u(2))))
    layers.append(_show(doc, fill, op(">=", row, 0)))
    return layers


def _details(doc, page):
    layers = []
    for offset in range(-3, 4):
        key = f"icon{offset+3}"
        icon = S(doc.string(key))
        center = 320 + offset * 72 + (0 if not offset else -48 if offset < 0 else 48)
        size = u(40) if offset else sel(op("==", page, 3), u(70), u(80))
        half = op("*", size, .5)
        image = ui.picture(key, "", rect(0, 0, 1, 1), fit="fill")
        doc.bind(key + ".asset", key, "image", icon)
        _place(doc, image, (op("-", u(center), half), op("-", u(360), half), size, size))
        layers.append(_show(doc, image, op("!=", icon, "")))
    for key, side in (("prev", "l"), ("next", "r")):
        material = CLASSIC + "dp_arrow_" + side
        arrow = ui.picture(key, material, rect(0, 0, 1, 1), fit="fill")
        doc.bind(key + ".image", key, "image", sel(S(doc.boolean(key + "Focus")), material + "on", material))
        layers.append(_place(doc, arrow, _bounds(doc, key)))
    return layers


def document():
    doc = HudDocument("jkx.pad_academy")
    page = S(doc.number("page"))
    moves = op("==", page, 2)
    background = ui.picture("back", CLASSIC + "datapad", dict(ui.FULL), fit="fill")
    doc.bind("back.image", "back", "image", sel(moves, CLASSIC + "datapad2", CLASSIC + "datapad"))
    glow = ui.picture("glow", "q4-decl/jk3/hud/player/menu_buttonback", rect(0, 0, 1, 1), fit="fill")
    bounds = _bounds(doc, "glow")
    _place(doc, glow, bounds)
    controls = ui.group("content", dict(ui.FULL), [
        _show(doc, ui.group("moves", dict(ui.FULL), _moves(doc)), moves),
        _show(doc, ui.group("details", dict(ui.FULL), _details(doc, page)),
              OR(op("==", page, 1), op("==", page, 3))),
        _show(doc, glow, AND(op(">", bounds[2], 0), op(">", bounds[3], 0))),
        # Preserve the converted material's animated scroll and additive stage.
        ui.picture("scanlines", CLASSIC + "scanlines", rect(0, 0, 640, 640), fit="fill")])
    # Match the centered objective labels, pointer and Moves viewport.
    canvas = anchor(doc, "cc", [
        _show(doc, background, S(doc.boolean("background"))),
        _show(doc, controls, S(doc.boolean("controls")))], scale=1, ident="canvas")
    # The second pass paints over a live Moves preview. Only the background
    # pass may cover the world outside the centered panel.
    backing = ui.group("backing", {**ui.FULL, "background-color": ui.colour([0, 0, 0, 1])}, [])
    return doc.build(ui.group("root", {**ui.FULL, "pointer-events": ui.keyword("none")},
                              [_show(doc, backing, S("background")), canvas]))
