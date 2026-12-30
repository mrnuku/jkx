# Copyright (C) 2026 JKX
"""Build the JKX HUD overlays and extend the stock objectives and subtitle layouts."""
from __future__ import annotations

import build_remastered_hud
import pad_academy
import status_selector
import status_campaign
import status_vehicle
import status_view
import status_network
import status_powers
import status_scores
import status_radar
import status_siege
import status_duel
import status_team
import status_chat
import status_center
import status_credits
import status_damage
import status_standings
import status_optics
import status_target
import status_messages
import status_academy
import status_outcast
import build_retained_screens as ui
import build_subtitles
from build_retained_screens import picture
from remastered_hud_base import AND, NOT, OR, S, HudDocument, anchor, num, op, rgb, sel, text_box, u, vec
from remastered_hud_objectives import objectives_document as stock_objectives, wrapped
from remastered_hud_status import full

from jkx_controls import controls_document, cursor_document, failure_document, siege_document
from jkx_mission_select import mission_loadout_document, mission_select_document
from jkx_network import hacking_document, network_document
from jkx_player_setup import arena_popup_document, force_allocation_document, player_setup_document
from jkx_saber_campaign import saber_campaign_document
from jkx_saber_setup import saber_setup_document


def _insert_after(bindings: list, ident: str, binding: dict) -> None:
    """Keep upstream paint order and catch missing or ambiguous upstream anchors."""
    index, = (i for i, item in enumerate(bindings) if item["id"] == ident)
    bindings.insert(index + 1, binding)


def subtitles_document() -> dict:
    page = build_subtitles.document()
    tint = {f"tint{i}": {"type": "number", "initial": 1} for i in range(4)}
    page["state"] = {**tint, **page["state"]}
    for node in ("line0", "line1", "aboveLine"):
        _insert_after(page["bindings"], node + ".text", {
            "id": node + ".color", "node": node, "property": "color", "value": [S(key) for key in tint],
        })
    return page


def datapad_text_color(doc: HudDocument, node: str, control: int, row: int | None = None):
    """Item_TextColor pulses focus. Item_ListBox_Paint uses steady white for the selected feeder row."""
    if row is None:
        selected = op("==", S(doc.number("datapad_focus", -1)), control)
        light = S(doc.number("datapad_pulse", 1))
    else:
        selected = op("==", S(doc.number("datapad_index", -1)), row)
        light = 1
    color = [sel(selected, light, S(doc.number(f"datapad_color{control}_{axis}", 1))) for axis in range(4)]
    doc.bind(node + ".color", node, "color", color)


def academy_pad(doc: HudDocument, page) -> list:
    """Academy SP ui/datapad*.menu. The Moves page follows datapadmoves.menu on the same canvas."""
    def label(key, value, cx, baseline, width, size, colour):
        node = text_box(key, "#str_230007", face="lowpixel", size=size, colour=rgb(colour),
                        baseline=u(baseline), center=u(cx), width=u(width))
        node["properties"]["display"] = ui.keyword("block")
        doc.bind(key + ".text", key, "text", S(doc.string(value)))
        return node

    controls = [label("ja-title", "datapad_title", 320, 25, 300, 30, "#8CDAFF")]
    details = []
    for tab, tint in ((1, "#DFB71F"), (3, "#849BDD")):
        key = f"ja-description{tab}"
        description = wrapped(key, "#str_230007", face="lowpixel", size=20, colour=rgb(tint),
                              x=40, width=560, baseline=66, lines=15)
        description["properties"]["white-space"] = ui.keyword("pre-line")
        doc.bind(key + ".text", key, "text", S(doc.string("datapad_desc")))
        doc.show(key, op("==", page, tab))
        details.append(description)
    details.append(label("ja-amount", "datapad_amount", 320, 411, 80, 20, "#8CDAFF"))
    controls.append(full("ja-detail", details))
    doc.show("ja-detail", OR(op("==", page, 1), op("==", page, 3)))
    moves = [label("ja-types", "moves_type", 150, 65, 250, 21, "#8CDAFF"),
             label("ja-moves-title", "datapad_tab2", 160, 127, 235, 21, "#8CDAFF"),
             label("ja-moves-hint", "moves_hint", 320, 462, 600, 17, "#FFAE00")]

    def move_text(key, value, left, baseline, width, size, lines=1):
        node = wrapped(key, "#str_230007", face="lowpixel", size=size,
                       colour=rgb("#8CDAFF" if lines > 1 else "#9D9DF4"),
                       x=left, width=width, baseline=baseline, lines=lines)
        if lines > 1:
            node["properties"]["white-space"] = ui.keyword("pre-line")
        doc.bind(key + ".text", key, "text", S(doc.string(value)))
        moves.append(node)

    move_text("ja-category", "moves_name", 27, 91, 250, 19)
    datapad_text_color(doc, "ja-category", 7)
    for row in range(12):
        move_text(f"ja-move-{row}", f"moves_row{row}", 28, 144 + row * 16, 248, 16)
        datapad_text_color(doc, f"ja-move-{row}", 8, row)
    move_text("ja-move-desc", "datapad_desc", 295, 313, 315, 15, 6)
    controls.append(full("ja-moves", moves))
    doc.show("ja-moves", op("==", page, 2))
    for tab, left in ((0, 20), (1, 140), (3, 260), (2, 380), (4, 500)):
        key = f"ja-tab{tab}"
        controls.append(label(key, f"datapad_tab{tab}", left+60, 439, 120, 21, "#FFAE00"))
        datapad_text_color(doc, key, tab)
    return controls


def classic_mission(doc: HudDocument) -> dict:
    """Retail datapadmission.menu and MissionInformation_Draw, on their centered 640x480 canvas."""
    blue = rgb("#829BD8")
    heading = text_box("mission-heading", "#str_200291", face="lowpixel", size=30, colour=rgb("#FFFFFF"),
                       baseline=u(77), x=u(96), width=u(450))
    doc.bind("mission-heading.text", "mission-heading", "text", S(doc.string("datapad_heading")))
    page = S(doc.number("datapad_page"))
    heading["properties"]["display"] = ui.keyword("block")
    doc.show("mission-heading", op("==", page, 0))
    rows = []
    for i in range(3):
        key = f"mission{i}"
        title = S(doc.string(key + "_title"))
        shot = S(doc.string(key + "_shot"))
        complete = S(doc.boolean(key + "_complete"))
        ink = ui.solid(blue)
        rim = vec(key + "-rim", [ui.circle_path("ring", 12, 12, 9, line=ui.stroke(ink, 2, minimum=1))],
                  ui.absolute(left=0, top=2, width=24, height=24))
        dot = vec(key + "-dot", [ui.circle_path("dot", 12, 12, 5, fill=ink)],
                  ui.absolute(left=0, top=2, width=24, height=24))
        doc.show(key + "-dot", complete)
        label = ui.label(key + "-text", "#str_230007", {"position": ui.keyword("relative"),
                         "margin-left": ui.length(u(20)), "width": ui.length(u(428)),
                         **ui.typeface("lowpixel", 24, 27, rgb("#50A4C6")), "white-space": ui.keyword("normal")})
        doc.bind(key + "-text.text", key + "-text", "text", title)
        symbol = picture(key + "-symbol", "", {"position": ui.keyword("relative"),
                         "image-offset-x": num(0), "margin-left": ui.length(u(216)), "width": ui.length(u(32)), "height": ui.length(u(32))}, fit="fill")
        symbol["properties"]["display"] = ui.keyword("none")
        doc.bind(key + "-symbol.image", key + "-symbol", "image", shot)
        doc.show(key + "-symbol", op("!=", shot, ""))
        row = ui.group(key, {"position": ui.keyword("relative"), "margin-bottom": ui.length(u(8))},
                       [rim, dot, label, symbol])
        row["properties"]["display"] = ui.keyword("none")
        doc.show(key, op("!=", title, ""))
        rows.append(row)
    empty = text_box("mission-empty", "#str_200935", face="lowpixel", size=21, colour=blue,
                     baseline=u(94), x=u(108), width=u(424))
    empty["properties"]["display"] = ui.keyword("none")
    doc.bind("mission-empty.text", "mission-empty", "text", S(doc.string("datapad_empty")))
    doc.show("mission-empty", AND(op("==", page, 0), op("==", S("mission0_title"), "")))
    listing = ui.group("mission-list", {**ui.absolute(left=u(88), top=u(85), width=u(458)),
                       "display": ui.keyword("flex"), "flex-direction": ui.keyword("column")}, rows)
    doc.bind("mission-list.visibility", "mission-list", "display", sel(op("==", page, 0), "flex", "none"))
    def artwork(key, asset, x, y, width, height, sx=1, sy=1):
        return picture(key, f"textures/jk2/gfx/{asset}", {
            **ui.absolute(left=u(x), top=u(y), width=u(width), height=u(height)),
            "image-offset-x": num(0), "transform": ui.transform(sx=sx, sy=sy)}, fit="fill")

    frame = artwork("datapad-frame", "hud/datapad2", 0, 0, 640, 480)
    details = []
    for tab, prong in ((1, "prong_on_w"), (2, "prong_on_i"), (3, "prong_on_f")):
        key = f"datapad-strip{tab}"
        details.append(full(key, [
            artwork(key + "-left", "hud/" + prong, 105, 285, 40, 80),
            artwork(key + "-right", "hud/" + prong, 496, 285, 40, 80, sx=-1)]))
        doc.show(key, op("==", page, tab))
    for i in range(7):
        size = 80 if i == 3 else 40
        cx = 320 if i == 3 else 320 + (i - 3) * 48 + (-20 if i < 3 else 20)
        node = f"datapad-icon{i}"
        # Material-backed icons need the retained material route. Explicit
        # texture offsets opt into the raw image path used by the frame.
        icon = picture(node, "_white", {**ui.absolute(left=u(cx-size/2), top=u(330-size/2), width=u(size), height=u(size)),
                                       "display": ui.keyword("none")}, fit="fill")
        image = S(doc.string(f"datapad_icon{i}"))
        doc.bind(node + ".image", node, "image", sel(S(doc.boolean("datapad_academy")), "", image))
        doc.show(node, op("!=", image, ""))
        details.append(icon)
    descriptions = []
    for tab, tint in ((1, "#DFB71F"), (2, "#50BF9E"), (3, "#849BDD")):
        key = f"datapad-description{tab}"
        description = wrapped(key, "#str_230007", face="lowpixel", size=20, colour=rgb(tint),
                              x=70, width=500, baseline=67, lines=None)
        description["properties"]["white-space"] = ui.keyword("pre-line")
        description["properties"]["display"] = ui.keyword("block")
        doc.bind(key + ".text", key, "text", S(doc.string("datapad_desc")))
        doc.show(key, op("==", page, tab))
        descriptions.append(description)
    amount = text_box("datapad-amount", "#str_230007", face="lowpixel", size=20, colour=blue,
                      baseline=u(310), x=u(346), width=u(40))
    doc.bind("datapad-amount.text", "datapad-amount", "text", S(doc.string("datapad_amount")))
    content = full("datapad-detail", [*details, *descriptions, amount], display=ui.keyword("none"))
    doc.show("datapad-detail", op("!=", page, 0))
    buttons = []
    for tab, (cx, y) in enumerate(((178, 400), (178, 438), (322, 438), (465, 438), (465, 400))):
        node = f"datapad-tab{tab}"
        buttons.append(text_box(node, "#str_230007", face="lowpixel", size=21, colour=blue,
                                baseline=u(y), center=u(cx), width=u(125)))
        doc.bind(node + ".text", node, "text", S(doc.string(f"datapad_tab{tab}")))
        datapad_text_color(doc, node, tab)
    for index, (side, x) in enumerate((("l", 265), ("r", 344))):
        # PAD_PREV and PAD_NEXT share JKX's imported hit and paint rectangles.
        hover = op("==", S(doc.number("datapad_hover")), 5 + index)
        node = f"datapad-arrow-{side}"
        asset = "menus/dp_arrow_" + side
        arrow = artwork(node, asset, x, 384, 32, 26)
        for axis, prop in enumerate(("left", "top", "width", "height")):
            value = S(doc.number(f"datapad_arrow{index}_{axis}"))
            doc.bind(node + "." + prop, node, prop, op("*", u(1), value))
        arrow["properties"]["display"] = ui.keyword("block")
        doc.show(node, op("!=", page, 0))
        stem = "textures/jk2/gfx/" + asset
        doc.bind(node + ".asset", node, "image", sel(hover, stem + "on", stem))
        buttons.append(arrow)
    academy = S(doc.boolean("datapad_academy"))
    frame["properties"]["display"] = ui.keyword("block")
    doc.show("datapad-frame", NOT(academy))
    outcast = full("outcast-controls", [content, *buttons])
    jedi = full("academy-controls", academy_pad(doc, page))
    doc.show("outcast-controls", NOT(academy))
    doc.show("academy-controls", academy)
    first, last = S(doc.number("mission_first")), S(doc.number("mission_last"))
    arrows = []
    for name, y, tip, available in (("mission-up", 85, 0, op(">", first, 0)),
                                    ("mission-down", 275, 10, op("<", first, last))):
        arrow = ui.path("arrow", [(0, 10 - tip), (8, tip), (16, 10 - tip)], fill=ui.solid(blue))
        arrows.append(vec(name, [arrow], ui.absolute(left=u(548), top=u(y), width=16, height=10)))
        doc.show(name, AND(op("==", page, 0), available))
    panel = anchor(doc, "cc", [frame, heading, listing, empty, *arrows, outcast, jedi], scale=1, ident="mission-canvas")
    return full("mission-page", [panel])


def objectives_document(*, strogg: bool) -> dict:
    page = stock_objectives(strogg=strogg)
    doc = HudDocument(page["id"])
    image = S("oq4_new_shot")
    doc.show("on-shot", AND(op("!=", image, ""), op("!=", image, "gfx/objectives/none")))
    _insert_after(page["bindings"], "on-shot-image.image", doc.bindings.pop())
    layers = page["root"]["children"]
    classic = S(doc.boolean("datapad_classic"))
    mission = classic_mission(doc)
    doc.show("mission-page", AND(classic, S("oq4.display")))
    layers = [full("wristcomm-layers", layers, display=ui.keyword("block")), mission]
    doc.show("wristcomm-layers", NOT(AND(classic, S("oq4.display"))))
    page["root"]["children"] = layers
    page["state"].update(doc.state)
    page["bindings"].extend(doc.bindings)
    return page


JKX_DOCUMENTS = {
    "status_optics.rui": status_optics.document,
    "status_target.rui": status_target.document,
    "status_sight.rui": status_target.sight_document,
    "status_messages.rui": status_messages.document,
    "status_flash.rui": status_view.flash,
    "status_network.rui": status_network.document,
    "status_powers.rui": status_powers.document,
    "status_scores.rui": status_scores.document,
    "status_radar.rui": status_radar.document,
    "status_siege.rui": status_siege.document,
    "status_duel.rui": status_duel.document,
    "status_team.rui": status_team.document,
    "status_chat.rui": status_chat.document,
    "status_credits.rui": status_credits.document,
    "status_center.rui": status_center.document,
    "status_damage.rui": status_damage.document,
    "status_standings.rui": status_standings.document,
    "status_notices.rui": status_standings.notices,
    "pad_academy.rui": pad_academy.document,
    "status_vehicle.rui": status_vehicle.document,
    "status_lock.rui": status_view.lock,
    "status_blob.rui": status_view.damage,
    "status_tint.rui": status_view.tint,
    "status_selector.rui": status_selector.document,
    "status_campaign.rui": status_campaign.document,
    "status_academy.rui": status_academy.document,
    "status_outcast.rui": status_outcast.document,
    "classic_controls.rui": controls_document,
    "classic_cursor.rui": cursor_document,
    "mission_failed.rui": failure_document,
    "classic_siege.rui": siege_document,
    "classic_round.rui": status_siege.round_document,
    "classic_briefing.rui": lambda: siege_document(briefing=True),
    "classic_objectives.rui": lambda: siege_document(objectives=True),
    "mission_loadout.rui": mission_loadout_document,
    "mission_select.rui": mission_select_document,
    "arena_network.rui": network_document,
    "arena_hacking.rui": hacking_document,
    "arena_popup.rui": arena_popup_document,
    "force_allocation.rui": force_allocation_document,
    "player_setup.rui": player_setup_document,
    "saber_campaign.rui": saber_campaign_document,
    "saber_setup.rui": saber_setup_document,
    "remastered_objectives.rui": lambda: objectives_document(strogg=False),
    "remastered_objectives_strogg.rui": lambda: objectives_document(strogg=True),
}


def outputs() -> dict[str, str]:
    from scrollbar import menu_geometry
    from menu_panels import menu_panels
    pages = {name: build_remastered_hud.render(lambda: menu_panels(menu_geometry(build()))) for name, build in JKX_DOCUMENTS.items()}
    text = ui.render(subtitles_document()).replace("build_retained_screens.py", "build_subtitles.py")
    pages["subtitles.rui"] = text.replace("\r\n", "\n")
    return pages
