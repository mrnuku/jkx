# Copyright (C) 2026 JKX
"""Outcast SP and MP status dials, selector rails and campaign datapad."""
from math import cos, radians, sin

import build_retained_screens as ui
from digits import digits
from gauge import force_gauge
from panels import artwork, rect
from status_scores import arena_score
from remastered_hud_base import AND, NOT, HudDocument, S, anchor, layout_state, op, sel, u


RED = [.835, .015, .015, 1]
GREEN = [0, .613, .097, 1]
BOX = (0, 0, 80, 80)
MATERIAL = "q4-decl/jk2/classic/"
PAGES = ("weapons", "inventory", "force")


def _visible(doc, node, condition):
    node["properties"]["display"] = ui.keyword("none")
    doc.show(node["id"], condition)
    return node


def _tinted(doc, ident, material, box):
    node = artwork(ident, material, box)
    node["properties"]["image-color"] = ui.colour([1, 1, 1, 1])
    doc.bind(ident + ".tint", ident, "image-color", [S("tintR"), S("tintG"), S("tintB"), 1])
    return node


def _arc(radius, start, end, samples=16):
    return [(u(40 + radius * cos(radians(a))), u(40 + radius * sin(radians(a))))
            for a in (start + (end - start) * i / samples for i in range(samples + 1))]


def _inner(right):
    # The two black faces share a rim. The shield face has a 45-degree
    # divider and the energy face separates two semicircles of unequal radii.
    line = ui.stroke(ui.solid(ui.rgb("#4f5a66")), u(1.45))
    face = [ui.circle_path("black", u(40), u(40), u(33 if right else 34.5), fill=ui.solid(ui.rgb("#000000"))),
            ui.circle_path("rim", u(40), u(40), u(30), line=line)]
    if right:
        contour = [(u(10), u(40)), *_arc(20, 180, 360, 24), (u(70), u(40))]
        face.append(ui.path("channel", contour, closed=False, stroke=line))
        contour = [(u(10), u(40)), *_arc(16, 180, 0, 24), (u(70), u(40))]
    else:
        contour = [_arc(30, -135, -135, 1)[0], *_arc(14, -135, 45, 24), _arc(30, 45, 45, 1)[0]]
    face.append(ui.path("split", contour, closed=False, stroke=line))
    return ui.vector("inner-right" if right else "inner-left", rect(*BOX), face)


def _shield(ident, outer, tint):
    radius = 25.5 if outer else 19
    parts = 4 if outer else 3
    pen = ui.stroke(ui.solid(tint), u(5.5), cap="round")
    bands = []
    for i in range(parts):
        gap = 7 if outer else 10
        start = -135 + i * 180 / parts
        arc = _arc(radius, start + gap, start + 180 / parts - gap)
        bands.append(ui.path(f"band{i}", arc, closed=False, stroke=pen))
    return ui.vector(ident, rect(*BOX), bands)


def _vitals(doc):
    armor = S(doc.number("armor"))
    health = S(doc.number("health"))
    level = S(doc.number("armorLevel"))
    arena = S("arena")
    layers = [_inner(False)]
    for name, outer, intensity in (("outer", True, op("-", level, 1)), ("inner", False, level)):
        layers.append(_shield(name, outer, [0, .613, 0, 1]))
        layers[-1]["properties"]["opacity"] = ui.number(0)
        doc.bind(name + ".opacity", name, "opacity", op("clamp", intensity, 0, 1))
    tic = ui.vector("armorTic", rect(*BOX), [
        ui.path("triangle", [(u(38), u(69.5)), (u(40), u(67.5)), (u(42), u(69.5))], fill=ui.solid(GREEN))])
    layers.append(_visible(doc, tic, S(doc.boolean("armorTic"))))
    number = digits(doc, "armorNumber", (30, 54, 6, 12), armor, GREEN)
    doc.bind("armorNumber.x", number["id"], "left", sel(arena, u(32), u(30)))
    layers.append(number)
    layers.append(ui.vector("healthDisc", rect(*BOX), [
        ui.path("semicircle", _arc(12.5, -135, 45, 24), fill=ui.solid(RED))]))
    layers[-1]["properties"]["opacity"] = ui.number(0)
    doc.bind("healthDisc.level", "healthDisc", "opacity", op("clamp", S(doc.number("healthLevel")), 0, 1))
    for mode in ("sp", "mp"):
        number = digits(doc, mode + "Health", (16, 40, 6, 12), health, RED, pad=mode == "sp")
        layers.append(_visible(doc, number, arena if mode == "mp" else NOT(arena)))
    frame = _tinted(doc, "leftFrame", MATERIAL + "hudleft", BOX)
    layers.append(_visible(doc, frame, NOT(S("datapad"))))
    # Extra low-armor warning on the arena dial.
    layers.append(_visible(doc, _shield("warning", False, [0, .1, 0, .65]), S(doc.boolean("armorFlash"))))
    return layers


# CG_DrawAmmo's seven left silhouettes on their original 16-unit square.
# Signed widths mirror the second half around the center of the dial.
_AMMO = (
    (12, 34, ((1, 0), (10, 2), (10, 7), (0, 7))),
    (13, 28, ((3, 0), (11, 4), (9, 10), (0, 7))),
    (15, 23, ((4, 0), (12, 5), (8, 11), (1, 6))),
    (19, 19, ((5, 0), (11, 6), (6, 11), (0, 5))),
    (23, 15, ((7, 0), (11, 8), (6, 12), (1, 4))),
    (29, 12, ((7, 2), (10, 10), (3, 12), (0, 4))),
    (34, 11, ((10, 2), (10, 11), (3, 11), (1, 2))),
)


def _ammo(doc):
    layers = []
    fraction = S(doc.number("ammoLevel"))
    for i in range(14):
        x, y, shape = _AMMO[i if i < 7 else 13 - i]
        points = [(u(10 - a / 1.6 if i < 7 else a / 1.6), u(b / 1.6)) for a, b in shape]
        ident = f"ammoTick{i}"
        # The right-hand tick origins in cg_main differ by one unit.
        box = rect(81 - x - 10 if i < 7 else x, y, 10, 10)
        layers.append(ui.vector(ident, box, [ui.path("tick", points, fill=ui.solid(ui.rgb("#ffa715")))]))
        layers[-1]["properties"]["opacity"] = ui.number(0)
        doc.bind(ident + ".level", ident, "opacity", op("clamp", op("-", op("*", fraction, 14), i), 0, 1))
    color = [S(doc.number("ammo" + c)) for c in "RGB"] + [1]
    ammo = S(doc.number("ammo", -1))
    number = digits(doc, "ammoNumber", (29, 26, 6, 12), ammo, color)
    doc.bind("ammoNumber.x", number["id"], "left", sel(S("arena"), u(30), u(29)))
    return _visible(doc, ui.group("ammunition", dict(ui.FULL), [number, *layers]), op(">=", ammo, 0))


def _equipment(doc):
    layers = [_inner(True)]
    power = S(doc.number("power", -1))
    glow = S(doc.number("powerGlow", 1))
    for variant in ("jk2sp", "jk2mp"):
        dial = force_gauge(doc, variant + "Power", variant, power, glow=glow)
        mode = S("arena") if variant == "jk2mp" else NOT(S("arena"))
        layers.append(_visible(doc, dial, AND(mode, op(">=", power, 0))))
    style = S(doc.number("style", -1))
    for index, name in enumerate(("fast", "med", "strong")):
        icon = artwork("style" + name, MATERIAL + "saber_styles" + name, (0, 0, 80, 40))
        layers.append(_visible(doc, icon, op("==", style, index)))
    layers.append(_ammo(doc))
    # The 16-unit message icon is centred on (6.5, 6.5), not on the
    # bounding box centre. The bezel stays visible when the lamp is dark.
    def lens(radius):
        return [(u(6.5 + radius * cos(radians(a))), u(6.5 + radius * sin(radians(a)))) for a in range(0, 360, 15)]

    lit = ui.vector("lamp", rect(33, 41, 16, 16), [
        ui.path("rim", lens(2.6), fill=ui.solid(ui.rgb("#690202"))),
        ui.path("light", lens(1.6), fill=ui.solid(ui.rgb("#b00303")))])
    layers.append(_visible(doc, lit, S(doc.boolean("messageLit"))))
    bezel = ui.vector("bezel", rect(33, 41, 16, 16), [
        ui.path("rim", lens(5.4), stroke=ui.stroke(ui.solid(ui.rgb("#424b55")), u(2.2)))])
    layers.append(_visible(doc, bezel, NOT(S("arena"))))
    frame = _tinted(doc, "rightFrame", MATERIAL + "hudrightframe", BOX)
    layers.append(_visible(doc, frame, NOT(S("datapad"))))
    return layers


def _strips(doc, pad):
    page = S(doc.number("padPage" if pad else "stripPage"))
    scale = S("hud.scale")
    height = op("*", op("*", S(doc.number("stripHeight")), 1.5), scale)
    center = op("*", op("-", 450, S("selectorY")), op("*", 1.5, scale))
    margin = op("*", op("+", 60, S("selectorX")), op("*", 1.5, scale))
    width = op("-", S("hud.width"), op("*", u(180), scale))
    layers = []
    for i, name in enumerate(PAGES):
        for upper in (True, False):
            key = ("pad" if pad else "strip") + name + ("Top" if upper else "Bottom")
            if pad:
                box = rect(110, 265 if upper else 323, 410, 60)
            else:
                box = ui.absolute(left=0, bottom=0, width=0, height=0)
                offset = center if upper else op("-", op("+", center, op("*", 3, scale)), height)
                for prop, value in (("left", margin), ("bottom", offset), ("width", width), ("height", height)):
                    doc.bind(key + "." + prop, key, prop, value)
            if upper:
                box["transform"] = ui.transform(sy=-1)
            node = ui.picture(key, "q4-decl/jk2/datapad/" + name, box, fit="fill")
            show = op("==", page, i + 1)
            layers.append(_visible(doc, node, show if pad else AND(show, op(">", height, 0))))
    return layers


def _frame(doc):
    doc.number("selectorX", 30)
    doc.number("selectorY", 410)
    opened = S(doc.boolean("stripOpen"))
    travel = S(doc.number("travel"))
    layers = _strips(doc, False)
    for side in ("left", "right"):
        key = side + "Prong"
        right = side == "right"
        prong = "textures/jk2/gfx/hud/prong_"
        node = _tinted(doc, key, prong + "off.tga", (0, 0, 40, 80))
        page = S("stripPage")
        image = sel(op("==", page, 2), prong + "on_i.tga",
                    sel(op("==", page, 3), prong + "on_f.tga", prong + "on_w.tga"))
        doc.bind(key + ".image", key, "image", sel(opened, image, prong + "off.tga"))
        offset = op("-", 504, travel) if right else op("+", 37, travel)
        doc.bind(key + ".left", key, "left", op("*", 1.5, op("+", S("selectorX"), offset)))
        doc.bind(key + ".top", key, "top", op("*", 1.5, op("-", S("selectorY"), 10)))
        if right:
            node["properties"]["transform"] = ui.transform(sx=-1)
        layers.append(anchor(doc, "br" if right else "bl", [node], ident=key + "Anchor"))
    return _visible(doc, ui.group("frame", dict(ui.FULL), layers), S("framing"))


def _dial(doc, right, children):
    side = "right" if right else "left"
    group = ui.group(side, rect(0, 0, 80, 80), children)
    x = S(doc.number(side + "X", 560 if right else 0))
    y = S(doc.number(side + "Y", 400))
    doc.bind(side + ".x", side, "left", op("*", 1.5, op("+", x, sel(S("datapad"), -34 if right else 34, 0))))
    doc.bind(side + ".y", side, "top", op("*", 1.5, op("-", y, sel(S("datapad"), 114, 0))))
    return group


def document():
    doc = HudDocument("jkx.status_outcast")
    layout_state(doc)
    for name in ("datapad", "framing", "arena"):
        doc.boolean(name)
    for channel in "RGB":
        doc.number("tint" + channel, 1)
    frame = _frame(doc)
    # The Outcast datapad is a stretched 640x480 sheet. The gameplay
    # dials instead scale independently about the two bottom corners.
    sx = op("/", S("hud.width"), 960)
    sheet = ui.group("sheet", {**rect(0, 0, 640, 480), "transform": ui.transform(),
                               "background-color": ui.colour([0, 0, 0, 1])}, _strips(doc, True))
    doc.bind("sheet.scale", "sheet", "transform", [op("*", 480, op("-", sx, 1)), 0, sx, 1, 0])
    children = [_visible(doc, sheet, S("datapad"))]
    for right in (False, True):
        group = _dial(doc, right, _equipment(doc) if right else _vitals(doc))
        key = group["id"] + "Anchor"
        scale = S("hud.scale")
        hscale = sel(S("datapad"), sx, scale)
        vscale = sel(S("datapad"), 1, scale)
        edge = {"right": 0} if right else {"left": 0}
        bounds = {**ui.absolute(**edge, bottom=0, width=960, height=720), "transform": ui.transform()}
        doc.bind(key + ".scale", key, "transform", [
            op("*", 480 if right else -480, op("-", 1, hscale)), op("*", 360, op("-", 1, vscale)), hscale, vscale, 0])
        layers = [group]
        if right:
            layers.extend(arena_score(doc, academy=False))
        children.append(ui.group(key, bounds, layers))
    status = _visible(doc, ui.group("dials", dict(ui.FULL), children), NOT(S("framing")))
    return doc.build(ui.group("root", {**ui.FULL, "pointer-events": ui.keyword("none")}, [frame, status]))
