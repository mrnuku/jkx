# Copyright (C) 2026 JKX
"""Outcast SP CG_DrawInformation and CG_MissionCompletion in the 640x480 HUD grid."""
import build_retained_screens as ui
from labels import classic_label
from panels import rect
from remastered_hud_base import AND, NOT, S, op, sel, u
from ticks import loading_bar, loading_stage


# CT_WHITE, CT_ICON_BLUE and CT_LTGOLD1 from shared/qcommon/q_color.c.
WHITE = [1, 1, 1, 1]
BLUE = [.567, .685, 1, .75]
GOLD = [.996, .796, .398, 1]


def _show(doc, node, condition):
    node["properties"]["display"] = ui.keyword("none")
    doc.bind(node["id"] + ".show", node["id"], "display", sel(condition, "block", "none"))
    return node


def _summary(doc):
    # CG_MissionCompletion advances by the width of the translated label.
    # Let the retained row measure both runs instead of assuming English widths.
    def row(index, x, y, width):
        key = f"jk2Summary{index}"
        caption = f"#str_{90067100 + index}"
        if index in (11, 19):
            return classic_label(key + "-heading", caption, (x, y, width, 18), u(13), WHITE, align="left")
        # Keep the trailing localized separator in the text run. Sizing two
        # separate flex boxes rounds away the last glyph on fractional scales.
        style = {"display": ui.keyword("inline"), "white-space": ui.keyword("pre")}
        label = ui.label(key + "-label", caption, {**style, **ui.typeface("profont", u(13), u(18), GOLD)})
        value = ui.label(key + "-value", "#str_230007", {
            **style, **ui.typeface("profont", u(13), u(18), WHITE)})
        doc.state[key] = {"type": "string", "initial": ""}
        doc.bind(key + ".text", value["id"], "text", S(key))
        return ui.group(key + "-row", {**rect(x, y, width, 18), "white-space": ui.keyword("pre"),
                                       "overflow": ui.keyword("hidden"), "text-overflow": ui.keyword("ellipsis")},
                        [label, value])

    top = [classic_label("summary-title", "#str_90067103", (0, 53, 640, 28), u(24), GOLD)]
    # Favorite Weapon sits two rows below Enemies Killed. Secret Areas
    # already includes the localized "of" and the map's secret count.
    top.extend(row(i, 75, y, 555 if i == 7 else 324) for i, y in ((4, 86), (6, 104), (7, 140)))
    top.extend(row(i, 404, 86 + 18 * (i - 8), 232) for i in range(8, 11))
    # Before the first saber use neither of the lower columns is drawn.
    bottom = [row(i, 404, 180 + 18 * (i - 11), 232) for i in range(11, 19)]
    bottom.extend(row(i, 140, 180 + 18 * (i - 19), 260) for i in range(19, 26))
    top.append(_show(doc, ui.group("saber-stats", dict(ui.FULL), bottom), S("jk.saber")))
    return _show(doc, ui.group("summary", dict(ui.FULL), top), AND(NOT(S("classic_opening")), S("jk.summary")))


def document():
    doc = ui.Document("outcast_loading")
    for key in ("classic_opening", "classic_continue", "jk.summary", "jk.saber"):
        doc.state[key] = {"type": "boolean", "initial": False}
    unknown = "q4-decl/jk2/controls/unknownmap"
    doc.state["jk.shot"] = {"type": "string", "initial": ""}
    doc.state["jk.message"] = {"type": "string", "initial": ""}
    doc.state["map_loading"] = {"type": "number", "initial": 0}
    shot = ui.picture("shot", unknown, dict(ui.FULL), fit="fill")
    doc.bind("shot.image", "shot", "image", sel(op("==", S("jk.shot"), ""), unknown, S("jk.shot")))
    opening = classic_label("opening", "#str_90067055", (10, 140, 620, 96), u(20), BLUE)
    opening["properties"].update({"white-space": ui.keyword("pre-line"), "line-height": ui.length(u(24))})
    message = classic_label("message", "#str_230007", (15, 20, 610, 24), u(20), WHITE, align="left")
    doc.bind("message.text", "message", "text", S("jk.message"))
    bar = loading_bar(doc, "loading", loading_stage(S("map_loading")), "jk2sp")
    prompt = classic_label("continue", "#str_200937", (15, 417, 610, 24), u(18), WHITE)
    # The shot fills the display. Text and the progress strip remain anchored
    # to the centered Classic canvas at widescreen aspect ratios.
    frame = ui.group("canvas", {**ui.absolute(top=0, width=960, height=720), "left": ui.length(50, "%"),
                                "margin-left": ui.length(-480)}, [
        _show(doc, opening, S("classic_opening")), _summary(doc), bar, message,
        _show(doc, prompt, S("classic_continue"))])
    return doc.build(ui.group("root", {**ui.FULL, "background-color": ui.colour([0, 0, 0, 1]),
                                       "pointer-events": ui.keyword("none")}, [shot, frame]))
