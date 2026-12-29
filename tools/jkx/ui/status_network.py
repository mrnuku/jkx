# Copyright (C) 2026 JKX
"""CG_DrawLagometer sample bands and CG_DrawDisconnect text over arena_network."""

import build_retained_screens as ui
from jkx_network import lagometer_top
from remastered_hud_base import AND, BOUND_TEXT, HudDocument, NOT, S, op, sel, u


def document():
    doc = HudDocument("jkx.status_network")
    scale = S(doc.number("hud.scale", 1))
    white = [1, 1, 1, 1]
    columns = []
    # Keep the two clocks on the same stretched 640x480 grid as Raven's
    # graph artwork. Frame offsets straddle 352, snapshots grow from 384.
    for band in ("frame", "ping"):
        for i in range(48):
            name = f"{band}{i}"
            value = S(doc.number(name))
            height = sel(op("<", value, 0), op("-", 0, value), value)
            if band == "frame":
                top = op("-", 352, op("max", 0, value))
                positive = op(">", value, 0)
                ink = [sel(positive, 1, 0), sel(positive, 1, 0), sel(positive, 0, 1), 1]
            else:
                top = op("-", 384, height)
                dropped = op("<", value, 0)
                delayed = S(doc.boolean(f"delayed{i}"))
                ink = [sel(dropped, 1, sel(delayed, 1, 0)), sel(dropped, 0, 1), 0, 1]
            box = ui.absolute(ui.length((640 - i) * 100 / 640, "%"), ui.length(0, "%"),
                              ui.length(100 / 640, "%"), ui.length(0, "%"))
            box["background-color"] = ui.colour(white)
            doc.bind(name + ".top", name, "top", op("*", top, 100 / 480))
            doc.bind(name + ".height", name, "height", op("*", height, 100 / 480))
            doc.bind(name + ".color", name, "background-color", ink)
            columns.append(ui.group(name, box))
    doc.show("chart", S(doc.boolean("chart")))
    chart = {**ui.FULL, "display": ui.keyword("none"), "top": ui.length(0, "%")}
    graph_top = lagometer_top(doc)
    doc.bind("chart.top", "chart", "top", op("*", op("-", graph_top, 336), 100 / 480))
    layers = [ui.group("chart", chart, columns)]

    def label(name, text, box, condition, size, face, tint, align):
        box.update(ui.typeface(face, u(16), u(16), tint))
        box.update({"display": ui.keyword("none"), "text-align": ui.keyword(align), "white-space": ui.keyword("pre")})
        doc.show(name, condition)
        doc.bind(name + ".size", name, "font-size", size)
        doc.bind(name + ".line", name, "line-height", size)
        layers.append(ui.label(name, text, box))

    # JKX adds ping and loss beside the original graph.
    label("figures", BOUND_TEXT, ui.absolute(left=0, right=ui.length(54 * 100 / 640, "%"), top=u(360)),
          S(doc.boolean("graph")), op("*", u(15), scale), "lowpixel", [.48, .9, 1, 1], "right")
    offset = op("min", 24, op("-", 48, op("*", 15, scale)))
    doc.bind("figures.top", "figures", "top", op("*", u(1), op("+", graph_top, offset)))
    doc.bind("figures.text", "figures", "text", S(doc.string("figures")))
    lagged = S(doc.boolean("lagged"))
    fixed = S(doc.boolean("fixed"))
    size = op("*", u(1), S(doc.number("size", 16)))
    for name, shift, ink, condition, face in (
        ("shadow", 2, [0, 0, 0, 1], fixed, "profont"),
        ("outcast", 0, white, fixed, "profont"),
        ("localized", 0, white, NOT(fixed), "lowpixel"),
    ):
        label(name, "#str_981196", ui.absolute(left=u(shift), right=-u(shift), top=u(100 + shift)),
              AND(lagged, condition), size, face, ink, "center")
    return doc.build(ui.group("network-root", ui.FULL, layers))
