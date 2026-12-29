# Copyright (C) 2026 JKX
"""Arena rankings, carrier status and local match notices."""
import build_retained_screens as ui
from remastered_hud_base import HudDocument, S, op, sel, u
from status_scores import name_runs


def _row(doc, key, center, y, width, points=15):
    # The upper-right stack starts below the last visible teammate and radar.
    # Clip each column independently even when a name contains color changes.
    size = op("*", op("*", u(1), points), S(doc.number(key + "Scale", 1)))
    row = name_runs(doc, key, center - width / 2, 0, width, size, centered=True)
    name = key + "Row"
    doc.bind(name + ".top", name, "top", op("-", op("*", u(1), y), op("*", .5, size)))
    return ui.group(name, {**ui.FULL, "top": ui.length(0)}, [row])


def document():
    doc = HudDocument("jkx.status_standings")
    scale = S(doc.number("hud.scale", 1))
    layers = [_row(doc, "clock", 595, op("+", S(doc.number("teamBottom")), 15), 79, 18.3)]
    for i in range(2):
        top = S(doc.number(f"rankTop{i}"))
        for field, center, width in (("carrier", 490, 90), ("flag", 585, 90), ("rank", 530, 120), ("score", 612, 44)):
            layers.append(_row(doc, f"{field}{i}", center, top, width))
    # The optional lagometer starts at 336 regardless of the scaled score dial.
    # Leave space for the label's lower half and its drop shadow above both.
    gap = op("-", 480, op("*", 100, scale))
    ceiling = op("-", 332, op("*", 7.5, S(doc.number("gapScale", 1))))
    gap = sel(S(doc.boolean("graph")), op("min", gap, ceiling), gap)
    layers.append(_row(doc, "gap", 586, gap, 103))
    return doc.build(ui.group("standings", ui.FULL, layers))


def notices():
    doc = HudDocument("jkx.status_notices")
    scale = S(doc.number("hud.scale", 1))
    academy = S(doc.boolean("academy"))
    layers = [_row(doc, "ready", 320, 98, 440), _row(doc, "countdown", 320, 125, 212, 27),
              _row(doc, "sudden", 320, 78, 430, 19.5), _row(doc, "respawn", 320, 344, 360, 18)]
    for i in range(4):
        layers.append(_row(doc, f"feed{i}", 115, op("*", 15 + i * 16, scale), 214))
        y = op("-", 480, op("*", 118 + (3 - i) * 16, scale))
        layers.append(_row(doc, f"chat{i}", 163, y, 316, sel(academy, 11.7, 15)))
    layers.append(_row(doc, "entry", 320, 192, 550))
    return doc.build(ui.group("notices", ui.FULL, layers))
