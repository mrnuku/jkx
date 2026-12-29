# Copyright (C) 2026 JKX
"""Academy SP CG_DrawInformation and ui/loadscreen.menu."""
import build_retained_screens as ui
from labels import classic_label
from outcast_loading import BLUE, WHITE, _show
from panels import artwork, panel, rect
from remastered_hud_base import AND, NOT, S, op, sel, u
from ticks import loading_bar, loading_stage


def _icons(doc, kind, limit, x, single, first, second, size, material):
    # CG_DrawLoadWeaponsPrintRow and CG_DrawLoadForcePrintRow center each
    # row separately inside its 540-unit item. There is no trailing pad.
    count = f"jk.{kind}Count"
    doc.state[count] = {"type": "number", "initial": 0}
    pitch = size + 12
    for i in range(limit):
        key = f"jk.{kind}{i}"
        ident = f"{kind}-{i}"
        doc.state[key] = {"type": "string", "initial": ""}
        row, col = divmod(i, 8)
        length = op("clamp", op("-", S(count), row * 8), 0, 8)
        left = op("-", u(x + 270 + 6 + pitch * col), op("*", u(pitch / 2), length))
        icon = artwork(ident, "q4-decl/jk3/classic/" + material, (0, second if row else single, size, size))
        doc.bind(ident + ".image", ident, "image", S(key))
        doc.bind(ident + ".left", ident, "left", left)
        if not row:
            doc.bind(ident + ".top", ident, "top", sel(op(">", S(count), 8), u(first), u(single)))
        yield _show(doc, icon, AND(op(">", S(count), i), NOT(op("==", S(key), ""))))


def _scanlines():
    # gfx/menus/scanlines_noscroll repeats 32 times down a 640-unit
    # square. Each repeat has eight pairs of lit and transparent bands.
    stripes = []
    for i in range(192):
        y = u(2.5 * i)
        bottom = y + u(1.25)
        stripes.append(ui.path(f"stripe-{i}", [(0, y), (u(640), y), (u(640), bottom), (0, bottom)],
                               fill=ui.solid(ui.rgb("#011258")), blend="additive"))
    return ui.vector("scanlines", rect(0, 0, 640, 480), stripes)


def document():
    doc = ui.Document("academy_loading")
    for key in ("classic_opening", "classic_continue"):
        doc.state[key] = {"type": "boolean", "initial": False}
    for key in ("jk.shot", "jk.message", "jk.briefing"):
        doc.state[key] = {"type": "string", "initial": ""}
    doc.state["map_loading"] = {"type": "number", "initial": 0}
    unknown = "q4-decl/jk3/controls/unknownmap"
    shot = artwork("shot", unknown, (25, 31, 266, 200))
    doc.bind("shot.image", "shot", "image", sel(op("==", S("jk.shot"), ""), unknown, S("jk.shot")))
    briefing = classic_label("briefing", "#str_230007", (300, 27, 325, 360), u(14), WHITE, align="left")
    briefing["properties"].update({"white-space": ui.keyword("pre-line"), "line-height": ui.length(u(18)),
                                   "overflow": ui.keyword("hidden"), "word-break": ui.keyword("break-word")})
    doc.bind("briefing.text", "briefing", "text", S("jk.briefing"))
    screen = ui.group("loadscreen", dict(ui.FULL), [
        artwork("back", "q4-decl/jk3/loading/load_back", (0, 0, 640, 480)), shot,
        *_icons(doc, "weapon", 16, 20, 280, 260, 305, 60, "w_icon_lightsaber"),
        *_icons(doc, "force", 12, 50, 385, 360, 400, 40, "f_icon_lt_heal"),
        briefing, panel("mapframe", (21, 29, 270, 203), None, border=[.298, .305, .690, 1], size=2),
        _scanlines()])
    opening = classic_label("opening", "#str_91130205", (10, 140, 620, 96), u(20), BLUE)
    opening["properties"].update({"white-space": ui.keyword("pre-line"), "line-height": ui.length(u(24))})
    message = classic_label("message", "#str_230007", (15, 20, 610, 24), u(20), WHITE, align="left")
    doc.bind("message.text", "message", "text", S("jk.message"))
    bar = loading_bar(doc, "loading", loading_stage(S("map_loading")), "jk3sp")
    # The second row of Force icons extends to 440. Reuse the completed
    # bar's space for the optional native continue gate.
    prompt = classic_label("continue", "#str_200937", (15, 447, 610, 24), u(18), WHITE)
    frame = ui.group("canvas", {**ui.absolute(top=0, width=960, height=720), "left": ui.length(50, "%"),
                                "margin-left": ui.length(-480)}, [
        _show(doc, opening, S("classic_opening")), _show(doc, screen, NOT(S("classic_opening"))),
        _show(doc, ui.group("progress", dict(ui.FULL), [bar]), NOT(S("classic_continue"))),
        message, _show(doc, prompt, S("classic_continue"))])
    return doc.build(ui.group("root", {**ui.FULL, "background-color": ui.colour([0, 0, 0, 1]),
                                       "pointer-events": ui.keyword("none")}, [frame]))
