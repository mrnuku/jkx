# Copyright (C) 2026 JKX
"""JKX startup view for RetainedUI_DrawInitialization, before retail banks load."""
from pathlib import Path
import re
import xml.etree.ElementTree as ET

import build_retained_screens as ui
from build_retained_scopes import center, radial


def wordmark():
    # The JKX icon contains three closed polygons. Keep a single continuous
    # gradient across them and fail generation if the source gains curves.
    icon = ET.parse(Path(__file__).resolve().parents[3] / "assets/icons/jkx.svg")
    gradient = icon.find(".//*[@id='color']")
    stops = [(float(stop.attrib["offset"]), ui.rgb(stop.attrib["stop-color"])) for stop in gradient]
    paint = ui.linear(*[(286 + 388 * float(gradient.attrib["x" + i]),
                         202 + 206.4 * float(gradient.attrib["y" + i])) for i in ("1", "2")], stops)
    outlines = icon.find(".//*[@id='letters']").attrib["d"].strip().removesuffix("Z").split("Z")
    shadows, letters = [], []
    for index, outline in enumerate(outlines):
        points = []
        commands = re.findall(r"[ML]\d+\s+\d+|[HV]\d+", outline)
        if not commands or "".join(commands) != outline.strip():
            raise ValueError(f"Unsupported JKX icon contour {outline}")
        for command in commands:
            if command[0] in "ML":
                x, y = map(int, command[1:].split())
            elif command[0] == "H":
                x = int(command[1:])
            else:
                y = int(command[1:])
            points.append((286 + .8 * (x - 20), 202 + .8 * (y - 128)))
        ink = ui.solid(ui.rgb("#080d1a"))
        shadows.append(ui.path(f"shadow-{index}", [(x, y + 8) for x, y in points],
                               fill=ink, stroke=ui.stroke(ink, 7.2)))
        letters.append(ui.path(f"letter-{index}", points, fill=paint,
                               stroke=ui.stroke(ui.solid([1, 1, 1, .48]), 1.6)))
    return ui.vector("wordmark", dict(ui.FULL), shadows + letters)


def document():
    doc = ui.Document("jkx.initialization")
    doc.state["message"] = {"type": "string", "initial": "#str_104343"}
    doc.state["step"] = {"type": "number", "initial": 0}
    doc.state["motion_reduced"] = {"type": "boolean", "initial": False, "cvar": "ui_retainedReducedMotion"}
    edge = {"fraction": 1}
    field = ui.vector("field", dict(ui.FULL), [
        ui.path("background", [(0, 0), (edge, 0), (edge, edge), (0, edge)], fill=ui.solid(ui.rgb("#030713")))
    ])
    glow = ui.vector("glow", dict(ui.FULL), radial("aura", [(0, .35), (238, 0)], "#19559a"))
    status = ui.label("status", "#str_104343", {
        **ui.absolute(left=32, top=506, width=896, height=32),
        **ui.typeface("marine", 18, 30, ui.rgb("#d9efff")), "text-align": ui.keyword("center"),
    })
    doc.bind("status.text", "status", "text", {"state": "message"})

    # UI initialization can skip a step between presents. Derive every tick
    # directly from the localized engine phase, including the initial zero.
    ticks = []
    for index in range(7):
        name = f"tick-{index}"
        box = ui.absolute(left=286 + index * 56, top=550, width=52, height=4)
        bar = ui.path("fill", [(0, 0), (52, 0), (52, 4), (0, 4)], fill=ui.solid(ui.rgb("#82d9ff")))
        ticks.append(ui.vector(name, {**box, "opacity": ui.number(.16)}, [bar]))
        doc.bind(name + ".opacity", name, "opacity", {"op": "select", "args": [
            {"op": "<=", "args": [index, {"state": "step"}]}, 1, .16]})
    progress = ui.group("progress", {**ui.FULL, "opacity": ui.number(1)}, ticks)
    canvas = center("canvas", [glow, wordmark(), status, progress], opacity=ui.number(1))
    for name, target, opacity, duration in (("arrive", "canvas", .25, 360), ("pulse", "progress", .65, 260)):
        doc.timelines.add(name, duration, [ui.track(target, "opacity", [
            (0, ui.number(1)), (.001, ui.number(opacity)), (duration, ui.number(1))])])
    for event, animation in (("onInit", "arrive"), ("onEnter", "arrive"), ("stepChanged", "pulse")):
        doc.events[event] = [{"op": "if", "condition": {"op": "!", "args": [{"state": "motion_reduced"}]},
                              "then": [{"op": "playTimeline", "timeline": animation}]}]
    result = doc.build(ui.group("screen", {**ui.FULL, "pointer-events": ui.keyword("none")}, [field, canvas]))
    result["canvas"]["minWidth"] = 960
    return result
