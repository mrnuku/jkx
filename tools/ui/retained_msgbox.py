"""The retained message box (docs/dev/ui-visual-design.md section 6): the
session's guis/msg.gui in the pop-up design, for every notice, question and
wait the engine raises (the UPDATES answer, a failed connection, a password
prompt, "connecting...").

Built by tools/ui/build_retained_screens.py, which writes and checks it with
the other retained screens. The stock box is the popup art 320 u wide with a
title in its slot, a message and up to two buttons; the session fills it
through GUI state and reads the button back as a command
(idSessionLocal::MessageBox, HandleMsgCommands). This document takes the same
state under the same names, so the session drives either box alike:

    title, message                       the texts, already localized
    visible_msgbox, visible_waitbox      a box with buttons, or a wait
    visible_left, visible_right, left, right     the two buttons and their labels
    visible_mid, mid                     the lone button and its label
    visible_entry, str_entry             a prompt's field and the text typed

and answers with the session verbs msgLeft, msgRight and msgMid, which the
session maps to the stock box's "left", "right" and "mid". The CD key and
download boxes keep the stock screen.

The dialog is the section 6 modal 560 dp wide, grown to 176 u for six lines of
message, with the pop-up's frame, title tab and energy (confirmation). It
opens as the session activates it and stands until the session takes it
down, so it has no leave of its own.
"""
from __future__ import annotations

from build_retained_screens import (CANVAS_W, FULL, U, Document, absolute, action_plate, colour, confirmation, fit_narrow, font, group,
                                    keyword, label, length, number, picture, typeface, walk_nodes)
from retained_create_server import text_row
from retained_saves import PLACEHOLDER
from retained_join_game import _eq, _s, _sel

WIDTH = 560.0                        # dp
HEIGHT_U, TOP_U = 176.0, 135.0       # u: 40 u taller than the stock modal about the same centre
ACTIONS_U = 136.0                    # u: the buttons' row
ACTION_W = 200.0                     # dp: OK, CANCEL, YES, NO and RETRY in every language
BODY = (33.0, 54.0, 6)               # dp: the message's left and top, and its lines
BODY_LINE = 22.0
ENTRY_TOP, ENTRY_ROW = 150.0, 36.0   # dp: a prompt's field under a short message
ENTRY_BYTES = 63                     # a password or an address


def _classic_notice(doc: Document, academy: bool) -> dict:
    """PC ui/error.menu and its arena counterpart share a 320-unit popup."""
    name = "jk3-notice" if academy else "jk2-notice"
    visible = _eq(_s("jk.notice"), 3 if academy else 2)
    title = "jk3" if academy else "jk2"
    white = [1, 1, 1, 1]
    layers = []

    def rect(x, y, w, h):
        return absolute(left=x * U, top=y * U, width=w * U, height=h * U)

    def panel(key, box, fill, border=None):
        props = {**rect(*box), "background-color": colour(fill), "pointer-events": keyword("none")}
        if border:
            props.update({"border-color": colour(border), "border-width": length(5 * U),
                          "box-sizing": keyword("border-box")})
        layers.append(group(name + "-" + key, props))

    def tile(asset, box):
        ident = name + "-piece-" + str(len(layers) + len(button_art))
        node = picture(ident, "", {**rect(*box), "pointer-events": keyword("none")}, fit="fill")
        doc.bind(ident + ".image", ident, "image", _sel(visible, f"q4-decl/{title}/controls/{asset}", ""))
        layers.append(node)
        return ident

    button_art = []
    if academy:
        panel("window", (10, 15, 300, 320), [.015, .015, .229, 1], [.988, .984, .121, 1])
        highlight = tile("menu_buttonback", (-20, 0, 85, 26))
        layers[-1]["properties"]["opacity"] = number(0)
        button_art.append(layers.pop())
    else:
        panel("window", (10, 15, 300, 320), [.8, .66, .15, 1])
        tile("warning", (10, 15, 300, 320))
        panel("shade", (10, 15, 300, 10), [0, 0, 0, .25])
        panel("inner", (30, 35, 250, 270), [.5, .41, .09, 1], [0, 0, 0, 1])
        # Preserve the asymmetric strip overlaps in the Outcast popup.
        for edge, y, spans in (("top", 10, ((64, 64), (184, 96), (128, 64))),
                               ("bottom", 330, ((64, 64), (128, 98), (172, 98)))):
            for x, w in spans:
                tile("ingame" + edge, (x, y, w, 8))
        for side, x in (("left", 0), ("right", 256)):
            for y, h in ((64, 64), (128, 64), (192, 96)):
                tile("ingame" + side, (304 if x else 0, y, 16, h))
            tile("ingame" + side + "corner", (x, 10, 64, 64))
            tile("ingame" + side + "cornerb", (x, 274, 64, 64))
        highlight = tile("button_back", (0, 0, 45, 26))
        layers[-1]["properties"]["image-color"] = colour([.37, .1, .1, 1])
        button_art.append(layers.pop())
        for asset, x, width in (("framebutton", 138, 45), ("leftbutton", 126, 13), ("rightbutton", 182, 13)):
            tile(asset, (x - 138, 0, width, 26))
            button_art.append(layers.pop())

    # Keep specific engine diagnostics, including localized connection failure titles.
    for slot, y, width, height in (("title", 50, 270, 30), ("message", 80, 200, 210)):
        ident = name + "-" + slot
        layers.append(label(ident, PLACEHOLDER, {**rect(160 - width / 2, y, width, height),
            **typeface("profont", 18, 22, white), "white-space": keyword("pre-wrap"),
            "text-align": keyword("center"), "overflow": keyword("hidden"), "pointer-events": keyword("none")}))
        doc.bind(ident + ".text", ident, "text", _s(slot))

    ident = name + "-ok"
    ink = [1, .682, 0, 1] if academy else white
    caption = label(ident + "-text", "#str_91209817" if academy else "#str_104339",
                    {**FULL, **typeface("profont", 18, 26 * U, ink), "text-align": keyword("center"),
                     "pointer-events": keyword("none")})
    states = doc.states(ident, {
        state: [(highlight, "opacity", number(1 if hot else 0))] if academy else [
            (highlight, "image-color", colour([.1, .37, .1, 1] if hot else [.37, .1, .1, 1]))]
        for state, hot in (("default", False), ("hover", True), ("focus", True), ("pressed", True), ("disabled", False))
    })
    layers.append(group(ident, rect(138, 295, 45, 26), [*button_art, caption], control={
        "role": "button", "label": caption["properties"]["text"]["value"], "states": states, "event": "msgPickRight"}))
    result = group(name, {**rect(158, 80, 320, 340), "display": keyword("none")}, layers)
    doc.bind(name + ".open", name, "display", _sel(visible, "block", "none"))
    return result


def _outside(doc, name, x, y, w, h):
    """Raven tests the menu rect, even where an item extends beyond its bottom."""
    edges = []
    for side, offset, delta, vertical in (("right", "left", x + w - 320, False),
                                         ("left", "right", 320 - x, False),
                                         ("bottom", "top", y + h - 240, True),
                                         ("top", "bottom", 240 - y, True)):
        ident = name + "-outside-" + side
        bounds = absolute(left=0, right=0) if vertical else absolute(top=0, bottom=0)
        bounds.update({side: length(0), offset: length(50, "%"), "margin-" + offset: length(delta * U),
                       "opacity": number(1)})
        states = doc.states(ident, {state: [(ident, "opacity", number(1))]
                                   for state in ("default", "disabled", "hover", "focus", "pressed")})
        edges.append(group(ident, bounds, control={"role": "button", "label": "#str_104340",
                           "focusable": False, "event": "msgPickRight", "states": states}))
    return edges


def _retry(doc, academy):
    """The bad-password challenge keeps the native connection attempt and return value."""
    name = "jk3-retry" if academy else "jk2-retry"
    title = "jk3" if academy else "jk2"
    shown = _eq(_s("jk.retry"), 3 if academy else 2)
    pieces = []

    def art(suffix, image, props):
        ident = name + "-" + suffix
        pieces.append(picture(ident, "", {**props, "pointer-events": keyword("none")}, fit="fill"))
        doc.bind(ident + ".image", ident, "image", _sel(shown, "q4-decl/" + title + "/controls/" + image, ""))
        return ident

    if academy:
        pieces.append(group(name + "-box", {**FULL, "background-color": colour([0, 0, .35, .9]),
                            "border-color": colour([0, 0, .8, 1]), "border-width": length(U),
                            "box-sizing": keyword("border-box")}))
    else:
        art("box", "menu_box_ingame", FULL)
    band = absolute(15, 7.5, 330, 30)
    art("strip", "menu_blendbox", band)
    pieces.append(label(name + "-title", "#str_91210972" if academy else "#str_90070964",
                        {**band, **typeface("profont", 19, 30, [.549, .854, 1, 1] if academy else [1]*4),
                         "text-align": keyword("center")}))
    ident = name + "-field"
    field_states = doc.states(ident, {
        state: [(ident, "background-color", colour([.25, .25, .25, .75 if hot else .5]))]
        for state, hot in (("default", False), ("hover", True), ("focus", True), ("pressed", True), ("disabled", False))
    })
    field = text_row(doc, ident, "#str_04321", 300, 24, "jk.secret", "msgEntered", 15, 45,
                     allow_empty=True, masked=True, caption=False, feedback=field_states)
    field["properties"].update({**absolute(30, 75, 300, 45), "background-color": colour([.25, .25, .25, .5])})
    parts = field["control"]["parts"]
    field["children"] = [node for node in field["children"] if node["id"] in (parts["viewport"], parts["validation"])]
    viewport = next(node for node in field["children"] if node["id"] == parts["viewport"])
    viewport["children"] = [node for node in viewport["children"] if node["id"] != ident + "-field"]
    pieces.append(field)
    if academy:
        pieces.append(group(name + "-border", {**absolute(30, 75, 300, 45), "pointer-events": keyword("none"),
                            "border-color": colour([.79, .64, .22, 1]), "border-width": length(U),
                            "box-sizing": keyword("border-box")}))
    buttons = [("done", 90, "#str_91210934", "msgPickLeft"), ("cancel", 125, "#str_104340", "msgPickRight")] if academy else [
        ("done", 110, "#str_90070931", "msgPickLeft")]
    for role, y, key, event in buttons:
        button = name + "-" + role
        bounds = absolute(30, y * U, 300, 45)
        glow = art(role + "-glow", "menu_buttonback", absolute(-15, 3 * U, 360, 39) if academy else FULL)
        pieces[-1]["properties"]["opacity"] = number(0)
        states = doc.states(button, {state: [(glow, "opacity", number(1 if hot else 0))]
                            for state, hot in (("default", False), ("hover", True), ("focus", True),
                                               ("pressed", True), ("disabled", False))})
        text = label(button + "-label", key, {**FULL, **typeface("profont", 19, 45, [1, .682, 0, 1] if academy else [1]*4),
                     "pointer-events": keyword("none"), "text-align": keyword("center")})
        pieces.append(group(button, bounds, [pieces.pop(), text], control={"role": "button", "event": event, "label": key, "states": states}))
    panel = group(name + "-panel", {**absolute(top=length(50, "%"), left=length(50, "%"), width=360, height=270),
                  "margin-left": length(-180), "margin-top": length(-135)}, pieces)
    root = group(name, {**FULL, "display": keyword("none")}, [*_outside(doc, name, 200, 150, 240, 180), panel])
    doc.bind(name + ".visible", name, "display", _sel(shown, "block", "none"))
    return root


def connection_document() -> dict:
    """UI_DrawConnectScreen paints the opaque miniFrame before the status rows."""
    doc = Document("jkx.connect")
    doc.state["jk.bindTitle"] = {"type": "number", "initial": 0}
    doc.session("connectAbort", "connectAbort")
    doc.events["onBack"] = [{"op": "action", "action": "connectAbort"}]
    layers = [picture("connect-frame", "", {**FULL, "pointer-events": keyword("none")}, fit="fill")]
    doc.bind("connect.frame", "connect-frame", "image", _sel(_eq(_s("jk.bindTitle"), 3),
             "q4-decl/jk3/controls/unknownmap_mp", "q4-decl/jk2/controls/unknownmap"))
    # Q4 has no global master MOTD in this handshake. Do not substitute
    # a cached server's greeting. Keep the PC layout in the 640 by 480 frame.
    for slot, y in (("map", 130), ("endpoint", 178), ("phase", 210), ("status", 306)):
        key = "connect." + slot if slot != "status" else slot
        doc.state[key] = {"type": "string", "initial": ""}
        for shadow in ([True, False] if slot in ("endpoint", "phase") else [False]):
            name = "connect-" + slot + ("-shadow" if shadow else "")
            offset = 2 * U if shadow else 0
            ink = [0, 0, 0, 1] if shadow else [1, 1, 1, 1]
            layers.append(label(name, PLACEHOLDER, {
                **absolute(12 + offset, y * U + offset, CANVAS_W - 24, 156 if slot == "status" else 44),
                **typeface("profont", 24, 33, ink), "text-align": keyword("center"),
                "white-space": keyword("pre-wrap"), "overflow": keyword("hidden")}))
            doc.bind(name + ".text", name, "text", _s(key))
    doc.state["connect.transfer"] = {"type": "boolean", "initial": False}
    # UI_DisplayDownloadInfo offsets are relative to the PC yStart of 130.
    # Only Academy shades the already painted connection artwork.
    shade = group("transfer-shade", {**FULL, "display": keyword("none"), "background-color": colour([0, 0, 0, .5])}, [])
    doc.bind("transfer.shade", "transfer-shade", "display",
             _sel(_eq(_s("jk.bindTitle"), 3), "block", "none"))
    transfer = [shade]
    for slot, y, caption in (("heading", 242, "#str_989950"), ("file", 266, ""),
                             ("bytes", 290, ""), ("remaining", 322, "#str_989951"),
                             ("eta", 346, ""), ("speed", 378, "#str_989952"), ("rate", 402, "")):
        name = "transfer-" + slot
        transfer.append(label(name, caption or PLACEHOLDER, {
            **absolute(12, y * U, CANVAS_W - 24, 35), **typeface("profont", 24, 33, [1]*4),
            "text-align": keyword("center"), "white-space": keyword("nowrap"), "overflow": keyword("hidden")}))
        if not caption:
            key = "transfer." + slot
            doc.state[key] = {"type": "string", "initial": ""}
            doc.bind(name + ".text", name, "text", _s(key))
    layers.append(group("transfer", {**FULL, "display": keyword("none")}, transfer))
    doc.bind("transfer.open", "transfer", "display", _sel(_s("connect.transfer"), "block", "none"))
    page = group("connect-page", {**absolute(top=0, width=CANVAS_W, height=720),
                 "left": length(50, "%"), "margin-left": length(-CANVAS_W / 2)}, layers)
    return fit_narrow(doc.build(group("screen", {**FULL, "background-color": colour([0, 0, 0, 1]),
                       "font-family": font("marine"), "font-size": length(16), "color": colour([1]*4)}, [page])))


def message_box_document() -> dict:
    doc = Document("openq4.msgbox")
    for name in ("title", "message", "left", "right", "mid", "str_entry"):
        doc.state[name] = {"type": "string", "initial": ""}
    for name in ("visible_msgbox", "visible_waitbox", "visible_left", "visible_right", "visible_mid", "visible_entry"):
        doc.state[name] = {"type": "boolean", "initial": False}
    for verb in ("msgLeft", "msgRight", "msgMid"):
        doc.session(verb, verb)
    left, top, lines = BODY
    body = label("msg-body", PLACEHOLDER, {**absolute(left=left, top=top, width=WIDTH - 2 * left, height=lines * BODY_LINE),
                                           **typeface("lowpixel", 17, BODY_LINE, [1, 1, 1, 0.8]), "white-space": keyword("pre-wrap"),
                                           "overflow": keyword("hidden")})
    doc.bind("msg-body.text", "msg-body", "text", {"state": "message"})
    # A prompt's message is a line or two; its field stands under them.
    doc.bind("msg-body.height", "msg-body", "height",
             {"op": "select", "args": [{"state": "visible_entry"}, ENTRY_TOP - top - 6, lines * BODY_LINE]})
    row_w = WIDTH - 2 * left
    doc.events["msgEntered"] = [{"op": "action", "action": "msgLeft"}]
    field = text_row(doc, "msg-entry", "#str_04321", row_w, 29, "str_entry", "msgEntered", ENTRY_BYTES, ENTRY_ROW, allow_empty=True,
                     caption=False)
    entry = group("msg-entry-rows", {**absolute(left=left, top=ENTRY_TOP, width=row_w, height=ENTRY_ROW), "display": keyword("none"),
                                     "flex-direction": keyword("column")}, [field])
    doc.bind("msg-entry-rows.display", "msg-entry-rows", "display", {"op": "select", "args": [{"state": "visible_entry"}, "flex", "none"]})
    mid = action_plate(doc, "msg_mid", PLACEHOLDER, (WIDTH - ACTION_W) / 2, U * ACTIONS_U, event="msgPickMid", width=ACTION_W)
    # Escape answers as the stock box's did: the trailing button of two, or
    # the lone one; a wait has no answer.
    doc.events["msgPickLeft"] = [{"op": "action", "action": "msgLeft"}]
    doc.events["msgPickMid"] = [{"op": "action", "action": "msgMid"}]
    doc.events["msgPickRight"] = [{"op": "if", "condition": {"state": "visible_right"}, "then": [{"op": "action", "action": "msgRight"}],
                                   "else": [{"op": "if", "condition": {"state": "visible_mid"},
                                             "then": [{"op": "action", "action": "msgMid"}]}]}]
    modal = confirmation(doc, "msg", PLACEHOLDER, PLACEHOLDER, None, yes_event="msgPickLeft", no_event="msgPickRight",
                         height_u=HEIGHT_U, top_u=TOP_U, actions_u=ACTIONS_U, contents=[body, entry, mid],
                         yes_key=PLACEHOLDER, no_key=PLACEHOLDER, initial="msg_no", width_dp=WIDTH, action_w=ACTION_W)
    nodes = {node["id"]: node for node in walk_nodes(modal)}
    # The title and its outline copies say the session's title.
    for ident in nodes:
        if ident == "msg-title" or ident.startswith("msg-title-outline-"):
            doc.bind(f"{ident}.text", ident, "text", {"state": "title"})
    for plate, shown, text in (("msg_yes", "visible_left", "left"), ("msg_no", "visible_right", "right"), ("msg_mid", "visible_mid", "mid")):
        nodes[plate]["properties"]["display"] = keyword("none")
        doc.bind(f"{plate}.display", plate, "display", {"op": "select", "args": [{"state": shown}, "block", "none"]})
        doc.bind(f"{plate}-label.text", f"{plate}-label", "text", {"state": text})
    # The session shows the box by activating it. The first control that is
    # there takes the focus: a prompt's field, the lone button, or the
    # trailing one of two (the stock box's cursor stood on it).
    doc.events["msgFocus"] = [{"op": "if", "condition": {"state": "visible_entry"}, "then": [{"op": "focus", "control": "msg-entry"}],
                               "else": [{"op": "if", "condition": {"state": "visible_mid"}, "then": [{"op": "focus", "control": "msg_mid"}],
                                         "else": [{"op": "if", "condition": {"state": "visible_right"},
                                                   "then": [{"op": "focus", "control": "msg_no"}]}]}]}]
    doc.events["msgShown"].append({"op": "call", "event": "msgFocus"})
    doc.events["onActivate"] = [{"op": "call", "event": "msgShow"}]
    doc.events["Prompt"] = [{"op": "setState", "values": {"str_entry": ""}}]
    doc.state["jk.escaped"] = {"type": "boolean", "initial": False}
    doc.events["onBack"] = [{"op": "setState", "values": {"jk.escaped": True}},
                            {"op": "call", "event": "msgPickRight"}]
    doc.state["jk.notice"] = {"type": "number", "initial": 0}
    doc.state["jk.retry"] = {"type": "number", "initial": 0}
    doc.state["jk.secret"] = {"type": "string", "initial": ""}
    doc.events["Prompt"][0]["values"].update({"jk.secret": "", "jk.escaped": False})
    regular = {"op": "&&", "args": [_eq(_s("jk.notice"), 0), _eq(_s("jk.retry"), 0)]}
    standard = group("msg-regular", {**FULL, "display": keyword("block")}, [modal])
    doc.bind("msg-regular.open", "msg-regular", "display", _sel(regular, "block", "none"))
    stage = group("jk-notices", {**absolute(top=0, width=CANVAS_W, height=720), "left": length(50, "%"),
                                "margin-left": length(-CANVAS_W / 2), "display": keyword("none")},
                  [_classic_notice(doc, False), _classic_notice(doc, True)])
    doc.bind("jk-notices.open", "jk-notices", "display", _sel(_eq(_s("jk.notice"), 0), "none", "block"))
    doc.events["onActivate"] = [{"op": "if", "condition": regular, "then": doc.events["onActivate"], "else": [
        {"op": "if", "condition": _eq(_s("jk.notice"), 3), "then": [{"op": "focus", "control": "jk3-notice-ok"}],
         "else": [{"op": "focus", "control": "jk2-notice-ok"}]}]}]
    for title in (2, 3):
        doc.events["onActivate"] = [{"op": "if", "condition": _eq(_s("jk.retry"), title),
            "then": [{"op": "focus", "control": f"jk{title}-retry-field"}], "else": doc.events["onActivate"]}]
    outside = group("jk3-notice-edges", {**FULL, "display": keyword("none")},
                    _outside(doc, "jk3-notice", 158, 80, 320, 320))
    doc.bind("jk3-notice-edges.open", outside["id"], "display", _sel(_eq(_s("jk.notice"), 3), "block", "none"))
    root = group("screen", {**FULL, "font-family": font("marine"), "font-size": length(16), "color": colour([1, 1, 1, 0.8])}, [standard, stage, outside, _retry(doc, False), _retry(doc, True)])
    return fit_narrow(doc.build(root))
