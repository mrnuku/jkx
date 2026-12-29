# Copyright (C) 2026 JKX
"""Academy MP fighter brackets and upper-right team radar."""
import build_retained_screens as ui
from panels import rect
from remastered_hud_base import HudDocument, NOT, S, anchor, op, sel, u


ARROW = "q4-decl/jk3/hud/radar/arrow_w"
CLIENTS = 32
CAPACITY = CLIENTS + 16


def _bracket(doc, i):
    key = f"bracket{i}"
    x, y, size, side = [S(doc.number(key + "." + field)) for field in ("x", "y", "size", "side")]
    half = op("*", .5, size)
    length = op("max", .5, op("*", .1, size))
    # Brackets follow the full projection, independent of the HUD scale.
    dx = op("/", S("hud.width"), 640)
    dy = u(1)
    for prop, unit, value in (("left", dx, op("-", x, half)), ("top", dy, op("-", y, half)),
                              ("width", dx, size), ("height", dy, size)):
        doc.bind(key + "." + prop, key, prop, op("*", unit, value))
    ink = [sel(op(">", side, 0), 0, 1), sel(op("<", side, 0), 0, 1), sel(op("==", side, 0), 1, 0), 1]
    edges = []
    for h in ("left", "right"):
        for v in ("top", "bottom"):
            for vertical in (False, True):
                edge = f"{key}-{h}-{v}-" + ("v" if vertical else "h")
                props = ui.absolute(**{h: 0, v: 0}, width=0, height=dy)
                props["background-color"] = ui.colour([1, 1, 1, 1])
                doc.bind(edge + ".tint", edge, "background-color", ink)
                doc.bind(edge + ".span", edge, "width", dx if vertical else op("*", dx, length))
                if vertical:
                    doc.bind(edge + ".rise", edge, "height", op("*", dy, length))
                edges.append(ui.group(edge, props))
    doc.show(key, op(">", S("brackets"), i))
    return ui.group(key, {**rect(0, 0, 0, 0), "display": ui.keyword("none")}, edges)


def _contact(doc, i, mate):
    key = f"mate{i}" if mate else f"contact{i}"

    def field(name):
        return S(doc.number(key + "." + name))

    props = {**rect(0, 0, 0, 0), "display": ui.keyword("none"), "image-color": ui.colour([1, 1, 1, 1])}
    if mate:
        pulse = field("pulse")
        size = op("*", op("+", 16, op("*", 4, pulse)), op("*", 60 / 128, field("height")))
        # CG_DrawRotatePic2 pivots around the centre of the glowing arrow.
        offset = op("*", .5, size)
        props["transform"] = ui.transform()
        doc.bind(key + ".heading", key, "transform", [0, 0, 1, 1, field("yaw")])
        tint = [pulse, 1, pulse, 1]
    else:
        size = field("size")
        # CG_DrawRadar keeps this fixed even as altitude scales the icon.
        offset = 4
        tint = [field(c) for c in "rgba"]
        doc.bind(key + ".image", key, "image", S(doc.string(key + ".icon")))
    doc.bind(key + ".tint", key, "image-color", tint)
    for prop, value in (("width", size), ("height", size), ("left", op("-", op("+", 580, field("x")), offset)),
                        ("top", op("-", op("+", 60, field("y")), offset))):
        doc.bind(key + "." + prop, key, prop, op("*", u(1), value))
    doc.show(key, op(">", S("mates" if mate else "contacts"), i))
    return ui.picture(key, ARROW if mate else "", props, fit="fill")


def document():
    doc = HudDocument("jkx.status_radar")
    for field in ("hud.width", "hud.top", "hud.right", "brackets", "contacts", "mates", "radarTop"):
        doc.number(field)
    doc.number("hud.scale", 1)
    aiming = S(doc.boolean("vehicleView"))
    doc.show("targets", aiming)
    targets = ui.group("targets", {**ui.FULL, "display": ui.keyword("none")},
                       [_bracket(doc, i) for i in range(CAPACITY)])
    layers = [ui.picture("dial", "q4-decl/jk3/hud/radar/radar",
                         {**rect(520, 0, 120, 120), "opacity": ui.number(.6)}, fit="fill")]
    layers.extend(_contact(doc, i, False) for i in range(CAPACITY))
    layers.extend(_contact(doc, i, True) for i in range(CLIENTS))
    layers.append(ui.picture("self", ARROW, rect(576.25, 56.25, 7.5, 7.5), fit="fill"))
    doc.bind("stack.top", "stack", "top", op("*", u(1), S("radarTop")))
    radar = anchor(doc, "tr", [ui.group("stack", rect(0, 0, 640, 480), layers)], ident="radar")
    doc.show("radar", NOT(aiming))
    return doc.build(ui.group("radar-root", ui.FULL, [targets, radar]))
