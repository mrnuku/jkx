# Copyright (C) 2026 JKX
"""Jedi panel turrets, Academy vehicle instruments and arena equipment gauges."""
from math import cos, radians, sin

import build_retained_screens as ui
from panels import artwork, rect
from remastered_hud_base import AND, S, HudDocument, anchor, op, rgb, sel, u


def _show(doc, node, condition):
    node["properties"]["display"] = ui.keyword("none")
    doc.show(node["id"], condition)
    return node


def _grid(key, x, y, width, height, divisions):
    # The additive grids have transparent margins beyond the visible bank.
    stops = [(0, rgb("#000858")), (.5, rgb("#060dc1")), (1, rgb("#000858"))]
    light = ui.linear((0, 0), (0, u(height)), stops)
    w, h = u(width), u(height)
    paths = [ui.path("field", [(0, 0), (w, 0), (w, h), (0, h)], fill=light, blend="additive")]
    line = ui.stroke(ui.solid(rgb("#264180")), u(.5))
    for i in range(divisions + 1):
        pos = w * i / divisions
        paths.append(ui.path(f"v{i}", [(pos, 0), (pos, h)], stroke=line, closed=False, blend="additive"))
    for i, pos in enumerate((h * .17, h * .83)):
        paths.append(ui.path(f"h{i}", [(0, pos), (w, pos)], stroke=line, closed=False, blend="additive"))
    return ui.vector(key + "-grid", rect(x, y, width, height), paths)


def _bank(doc, key, x, y, height, color, count=5):
    """swoopvehiclehud and tauntaunhud use four lamps per hull tic, three elsewhere."""
    hull = key == "shield"
    width, step, lamps = (31, 18, 4) if hull else (14, 12, 3)
    children = [_grid(key, x + 5 if hull else x - 1, y, 220 if hull else 64, height, 48 if hull else 16)]
    tint = [op("*", channel, S(doc.number(f"{key}{axis}", 1))) for axis, channel in enumerate(rgb(color)[:3])]
    masks = []
    for j in range(lamps):
        pos = u(width * ((18 if hull else 7) + 9 * j) / (64 if hull else 32))
        for k, (line, alpha) in enumerate(((3.6, .11), (2.4, .38), (1, 1))):
            pen = ui.stroke(ui.solid([1, 1, 1, alpha]), u(line), cap="round")
            masks.append(ui.path(f"lamp-{j}-{k}", [(pos, u(height * .32)), (pos, u(height * .65))],
                                 stroke=pen, closed=False))
    for i in range(count):
        name = f"{key}_tic{i + 1}"
        props = {**rect(x + i * step, y, width, height), "background-color": ui.colour([0, 0, 0, 0])}
        children.append(ui.group(name, props, mask={"paths": masks}))
        doc.bind(name + ".tint", name, "background-color", [*tint, S(doc.number(name))])
    return _show(doc, ui.group(key, dict(ui.FULL), children), S(doc.boolean(key)))


def _walker_dial():
    # CG_DrawATSTHud places two 128-unit layers in the same 100-unit box.
    # The outer ring has eight recessed arcs centred halfway between spokes.
    def point(angle, radius):
        return (u((64 + radius * cos(radians(angle))) * 100 / 128),
                u((63.5 + radius * sin(radians(angle))) * 100 / 128))

    box = (5, 378, 100, 100)
    white = ui.solid(rgb("#ffffff"))
    base = ui.vector("circle_base", rect(*box), [
        ui.path("face", [point(a, 50) for a in range(0, 360, 5)],
                fill=ui.solid(rgb("#ffffff", 131 / 255)), stroke=ui.stroke(white, u(3 * 100 / 128)))])
    rim = []
    for angle in range(0, 360, 45):
        for radius, start, end in ((61.8, -14, 14), (56, 14, 31)):
            rim.extend(point(angle + start + (end - start) * i / 6, radius) for i in range(7))
    frame = ui.vector("circle_base_frame", rect(*box), [
        ui.path("rim", rim, stroke=ui.stroke(white, u(2.3 * 100 / 128), join="round"))])
    return base, frame


def _equipment(doc):
    # CG_DrawJetpackFuel uses the viewport's entire 640x480 grid. Its
    # coloured segment alone is flush against the left border.
    layers = []
    side, edge = S(doc.number("side")), S(doc.number("edge"))
    for key, x, y in (("jetpack", 560, 230), ("cloak", S(doc.number("cloakX")), 220),
                      ("eweb", S(doc.number("ewebX")), 290)):
        level = S(doc.number(key))
        filled = [0, 0, .6, .8] if key == "cloak" else [.5, 0, 0, .8]
        empty = [.1, .1, .3, .1] if key == "cloak" else [.5, .5, .5, .1]
        black = [0, 0, 0, 1]
        parts = []
        for part, left, top, width, height, color in (
            ("top", x, y, 20, edge, black), ("bottom", x, op("-", y + 100, edge), 20, edge, black),
            ("left", x, y, side, 100, black), ("right", op("-", op("+", x, 20), side), y, side, 100, black),
            ("fill", x if key == "jetpack" else op("+", x, 1), op("-", y + 101, level),
             19, op("max", 0, op("-", level, 1)), filled),
            ("empty", op("+", x, 1), y + 1, 19, op("-", 100, level), empty),
        ):
            name = key + "-" + part
            props = {"position": ui.keyword("absolute"), "background-color": ui.colour(color)}
            for prop, value, extent in (("left", left, 640), ("top", top, 480),
                                        ("width", width, 640), ("height", height, 480)):
                props[prop] = ui.length(0, "%")
                doc.bind(name + "." + prop, name, prop, op("*", value, 100 / extent))
            parts.append(ui.group(name, props))
        layers.append(_show(doc, ui.group(key, dict(ui.FULL), parts), op(">", level, 0)))
    return _show(doc, ui.group("equipment", dict(ui.FULL), layers), op("==", S("page"), "equipment"))


def document():
    doc = HudDocument("jkx.status_vehicle")
    page = S(doc.string("page"))
    for key in ("hud.left", "hud.right", "hud.top", "hud.bottom"):
        doc.number(key)
    doc.number("hud.scale", 1)
    panel = op("==", page, "panel")

    def image(name, source, box, mirror=False):
        node = artwork(name, "_white", box)
        if mirror:
            node["properties"]["transform"] = ui.transform(sx=-1)
        path = S(doc.string(source))
        doc.bind(name + ".image", name, "image", path)
        return _show(doc, node, AND(panel, op("!=", path, "")))

    # Panel artwork brackets the view, independently of the instrument
    # scale. A bottom-anchored sight moves off the aim ray as scale grows.
    overlays = [anchor(doc, "cl", [image("left-overlay", "overlay", (30, 90, 128, 300))], scale=1),
                anchor(doc, "cr", [image("right-overlay", "overlay", (482, 90, 128, 300), True)], scale=1)]
    left = []
    health = ui.group("panel-fill", {**rect(18, 439, 87, 19), "background-color": ui.colour([0, 1, 0, .5])})
    doc.bind("panel-fill.width", "panel-fill", "width", op("*", u(87), S(doc.number("fraction"))))
    left.append(_show(doc, ui.group("panel-meter", dict(ui.FULL), [
        ui.group("panel-base", {**rect(14, 430, 94, 32), "background-color": ui.colour([0, 0, 0, .3])}),
        health, image("panel-frame", "panelFrame", (2, 416, 128, 64)),
    ]), AND(panel, S(doc.boolean("panelHealth")))))

    turbo = S(doc.number("turbo"))
    charged = S(doc.boolean("charged"))
    bar = ui.group("turbo", {**rect(207, 456, 3, 14), "background-color": ui.colour([1, 0, 0, 1])})
    doc.bind("turbo.tint", "turbo", "background-color", [sel(charged, 0, 1), sel(charged, 1, 0), 0, 1])
    doc.bind("turbo.top", "turbo", "top", op("*", u(1), op("-", 470, turbo)))
    doc.bind("turbo.height", "turbo", "height", op("*", u(1), turbo))
    linked = ui.group("linked", {**rect(426, 456, 3, 14), "background-color": ui.colour([0, 1, 1, 1])})
    center = [bar, _show(doc, linked, S(doc.boolean("linked")))]
    art = "q4-decl/jk3/classic/"
    for key, x in (("left", 200), ("right", 420)):
        frame = artwork(key + "-frame", art + "vehicle_frame", (x, 430, 16, 64))
        if key == "right":
            frame["properties"]["transform"] = ui.transform(sx=-1)
        center.append(_show(doc, frame, S(doc.boolean("shield"))))
    center.extend([
        _bank(doc, "shield", 203, 432, 16, "#cf0000", 12),
        _bank(doc, "speed", 216, 455, 16, "#5bcdfd"),
        _bank(doc, "animal", 286, 455, 16, "#5bcdfd"),
        _bank(doc, "armor", 287, 455, 16, "#00be16"),
        _bank(doc, "ammo", 358, 455, 16, "#df9801"),
        _bank(doc, "upper", 358, 455, 10, "#df9801", 4),
        _bank(doc, "lower", 358, 467, 10, "#df9801", 4),
    ])
    # CG_DrawATSTHud adds the walker silhouette after the health tics.
    silhouette = artwork("atst_dam", art + "atst_dam", (10, 388, 90, 80))
    for node in (*_walker_dial(), silhouette):
        left.append(_show(doc, node, op("==", page, "walker")))
    reticle = image("reticle", "reticle", (0, 0, 1, 1))
    size = op("*", S(doc.number("reticleSize")), u(1))
    for prop, base in (("left", 320), ("top", 240), ("width", 0), ("height", 0)):
        doc.bind("reticle." + prop, "reticle", prop, op("-", u(base), op("*", .5, size)) if base else size)
    # CG_DrawATSTHud's left dial and centre health bank share one row.
    # At high scale fit that pair together without pushing the dial out.
    width = S(doc.number("hud.width", 960))
    walker_scale = op("min", S("hud.scale"), op("/", width, u(2 * (105 + 120))))
    scale = sel(op("==", page, "walker"), walker_scale, S("hud.scale"))
    return doc.build(ui.group("vehicle-root", {**ui.FULL, "pointer-events": ui.keyword("none")}, [
        *overlays, anchor(doc, "bl", left, scale=scale), anchor(doc, "bc", center, scale=scale),
        anchor(doc, "cc", [reticle], scale=1), _equipment(doc)]))
