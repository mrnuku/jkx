# Copyright (C) 2026 JKX
"""Outcast and Academy MP cg_info.c, CG_DrawInformation and CG_LoadBar."""
import build_retained_screens as ui
from labels import classic_label
from panels import rect
from remastered_hud_base import AND, S, op, sel, u
from ticks import loading_bar, loading_stage


def document():
    doc = ui.Document("arena_loading")
    for key in ("jk.academy", "classic_siege"):
        doc.state[key] = {"type": "boolean", "initial": False}
    for key in ("map_loading", "jk.lineCount", "jk.remoteCount"):
        doc.state[key] = {"type": "number", "initial": 0}
    for key in ("jk.shot", "jk.motd", *(f"jk.line{i}" for i in range(18))):
        doc.state[key] = {"type": "string", "initial": ""}
    # The native MP session holds this screen until the join card is ready.
    # Present restores opacity when the same document is reused on rotation.
    for event, duration, target in (("present", 1, 1), ("handoff", 250, 0)):
        track = ui.track("root", "opacity", [(0, ui.number(1)), (duration, ui.number(target))])
        doc.timelines.add(event, duration, [track])
        doc.events[event] = [{"op": "playTimeline", "timeline": event}]

    academy = S("jk.academy")
    unknown = "q4-decl/jk2/controls/unknownmap"
    fallback = sel(academy, "q4-decl/jk3/controls/unknownmap_mp", unknown)
    shot = ui.picture("shot", unknown, dict(ui.FULL), fit="cover")
    doc.bind("shot.image", "shot", "image", sel(op("==", S("jk.shot"), ""), fallback, S("jk.shot")))

    def row(name, visible, y, value):
        layers = []
        for suffix, offset, tint in (("-shadow", 2, 0), ("-label", 0, 1)):
            ident = name + suffix
            caption = classic_label(ident, "#str_230007", (4 + offset, offset, 632, 18),
                                    u(16), [tint, tint, tint, 1])
            doc.bind(ident + ".text", ident, "text", value)
            layers.append(caption)
        node = ui.group(name, {**rect(0, 0, 640, 20), "display": ui.keyword("none")}, layers)
        doc.bind(name + ".show", name, "display", sel(visible, "block", "none"))
        doc.bind(name + ".top", name, "top", y)
        return node

    # CG_DrawInformation reserves the upper area for connection status.
    # Remote hosts separate name/pure/MOTD from map data by ten units.
    # The server rules end at gametype in Siege. The session publishes
    # only applicable lines, including any blank row before the rule text.
    rows = []
    spacious = AND(academy, op("<", S("jk.lineCount"), 16))
    for i in range(18):
        y = u(96)
        if i:
            gap = AND(op(">", S("jk.remoteCount"), 0), op("<", S("jk.remoteCount"), i))
            y = op("+", sel(spacious, u(148 + (i - 1) * 18), u(148 + (i - 1) * 16)), sel(gap, u(10), 0))
        rows.append(row(f"line{i}", op(">", S("jk.lineCount"), i), y, S(f"jk.line{i}")))
    rows.append(row("motd", AND(academy, op("!=", S("jk.motd"), "")), u(433), S("jk.motd")))
    # MP titles share the same nine ticks and baseline.
    bar = loading_bar(doc, "loading", loading_stage(S("map_loading")), "jk2mp")
    canvas = ui.group("canvas", {**ui.absolute(top=0, width=960, height=720), "left": ui.length(50, "%"),
                                 "margin-left": ui.length(-480)}, [bar, *rows])
    return doc.build(ui.group("root", {**ui.FULL, "opacity": ui.number(1), "background-color": ui.colour([0, 0, 0, 1]),
                                       "pointer-events": ui.keyword("none")}, [shot, canvas]))
