# Copyright (C) 2026 JKX
"""Compose JKX multiplayer pages around the pristine retained Q4 documents."""
from __future__ import annotations

from contextlib import contextmanager

from build_retained_screens import (ASPECT_STATE, CANVAS_W, FULL, U, Document, absolute, colour,
                                    fit_narrow, font, group, keyword, label, length, number, path,
                                    picture, solid, text_times, typeface, variant_is, vector, walk_nodes)
from academy import sky
from classic_menu import canvas as menu_canvas, dropdown, entrance, focus_states, highlight as classic_highlight, outcast_sky
from composition import extend, match_number_row, text_row
from retained_create_server import (CAPTURE_TYPES, CREATE_TABS, FRAG_TYPES, MAP_ROWS, OPTIONS, ROW_PITCH,
                                    SETTINGS, VALUE_X, among, create_server_document, show_when)
from retained_join_game import (DETAIL_SETTINGS, FAVORITE_KEYS, JOIN_ROWS, KEY_FAVORITES,
                                KEY_SEARCH_HINT, _and, _eq, _ne, _not, _or, _s, _sel, join_game_document)
from retained_mp_menus import CROSSHAIRS, dedupe_symbols, stack_row, welcome_document
from retained_mp_page import DEEPER, multiplayer_document
from retained_msgbox import message_box_document
from retained_play import classic_play
from retained_saves import PLACEHOLDER
from retained_touch_mp import touch_mp_welcome
from scrollbar import classic_scrollbar
from ticks import loading_bar

# Allow two digits and the trailing period in both 196-unit roster rows.
SLOT_NUMBER_WIDTH = 30


@contextmanager
def _before(doc, binding, timeline=None):
    """Preserve the relative evaluation order of the surrounding stock controls."""
    def detach(items, anchor):
        index = next(i for i, item in enumerate(items) if item["id"] == anchor)
        tail = items[index:]
        del items[index:]
        return tail

    bindings = detach(doc.bindings, binding)
    timelines = detach(doc.timelines.items, timeline) if timeline else []
    yield
    doc.bindings.extend(bindings)
    doc.timelines.items.extend(timelines)


def _nodes(result):
    return {node["id"]: node for node in walk_nodes(result["root"])}


def _insert_before(table, additions):
    """Keep declarations with their neighboring controls in the serialized page."""
    for keys in additions.values():
        for key in keys:
            table.pop(key, None)
    reordered = {}
    for key, value in table.items():
        if key in additions:
            reordered.update(additions.pop(key))
        reordered[key] = value
    if additions:
        raise KeyError(f"Missing stock controls: {list(additions)}")
    table.clear()
    table.update(reordered)


@contextmanager
def _declare_before(table, key):
    existing = set(table)
    yield
    _insert_before(table, {key: {k: v for k, v in table.items() if k not in existing}})


def quick_bot_button(doc: Document, ident: str, event: str, caption: dict, glow_box: dict,
                     box: dict, available: dict, *, slot: int = 0) -> dict:

    glow = picture(ident + "-glow", "", {**glow_box, "opacity": number(0), "pointer-events": keyword("none")}, fit="fill")
    doc.bind(ident + ".glow", glow["id"], "image", {"op": "select", "args": [
        available, {"op": "select", "args": [{"state": "create.draft.academy"},
            "q4-decl/jk3/controls/menu_buttonback", "q4-decl/jk2/controls/menu_buttonback"]}, ""]})
    states = doc.states(ident, {state: [(glow["id"], "opacity", number(alpha))] for state, alpha in
                                [("default", 0), ("disabled", 0), ("hover", 1), ("focus", 1), ("pressed", 1)]})
    if slot:
        # UI_TeamMember_HandleKey changes the same live cvar as Create Server.
        doc.events["onRightClick::" + ident] = [{"op": "call", "event": f"draft{slot}Prev"}]
        doc.bind(ident + ".enabled", ident, "enabled", {"state": f"create.draft{slot}.enabled"})
    return group(ident, box, [glow, caption], control={"role": "button", "event": event, "states": states,
                                                       "detail": 1 if slot else 2 if event == "quickBotsDone" else 0,
                                                       "label": "#str_42926" if event == "quickBotsDone" else "#str_231231"})


def arena_popup(doc: Document, *, advanced=False, outcast=False) -> dict:
    """Both titles use advancedcreateserver.menu. Academy also has quickbots.menu."""
    from build_retained_screens import ASPECT_STATE, TEXT_STATE, picture

    name = "advanced" if advanced else "quickBots"
    prefix = "advanced" if advanced else "quick"
    panel = "outcast-server" if outcast else "advanced-server" if advanced else "quick-bots"
    flag = name + ".visible"
    doc.state[flag] = {"type": "boolean", "initial": False}
    visible = {"op": "&&", "args": [{"state": flag}, {"state": "create.draft." + prefix}]}
    for action, opened in (("Show", True), ("Hide", False)):
        doc.events[name + action] = [{"op": "setState", "values": {flag: opened}}]
    if not advanced:
        doc.session("createQuickEscape", "createQuickEscape")
        doc.events["quickBotsBack"] = [{"op": "action", "action": "createQuickEscape"},
                                       {"op": "call", "event": "quickBotsHide"}]
    doc.events[name + "Show"].append({"op": "action", "action": "createArenaButton"})
    doc.events[name + "Done"] = [{"op": "action", "action": "createArenaButton"},
                                {"op": "call", "event": name + "Hide"}]
    if advanced:
        title = {"state": "create.draft.academy"}
        visible = {"op": "&&", "args": [visible, {"op": "!", "args": [title]} if outcast else title]}
    if outcast:
        prefix = "outcast"
    # Outcast's smaller frame is 10 virtual pixels above screen center.
    width, height = (340, 300) if outcast else (560, 380) if advanced else (440, 380)
    half = {"op": "*", "args": [{"state": ASPECT_STATE}, 360]}
    scale = {"op": "min", "args": [U, {"op": "/", "args": [half, width/2+5]}]}

    def scaled(n):
        return {"op": "*", "args": [scale, n]}

    def box(x, y, w, h, parent_w=width, parent_h=height):
        return absolute(length(100*x/parent_w, "%"), length(100*y/parent_h, "%"),
                        length(100*w/parent_w, "%"), length(100*h/parent_h, "%"))

    def ink(name, rect, size, tint, key=PLACEHOLDER, state=None):
        label_node = label(name, key, {**rect, **typeface("profont", size*U, (size+2)*U, tint), "white-space": keyword("nowrap"),
                                      "text-align": keyword("center"),
                                      "overflow": keyword("hidden"), "pointer-events": keyword("none")})
        if state:
            doc.bind(name + ".text", name, "text", {"state": state})
        for prop, amount in (("font-size", size), ("line-height", size+2)):
            doc.bind(name + "." + prop, name, prop, {"op": "/", "args": [scaled(amount), {"state": TEXT_STATE}]})
        return label_node

    elements = (advanced_rules(doc, visible, box, ink, outcast) if advanced else quick_bots(doc, visible, box, ink))
    frame = group(panel + "-panel", absolute(0, 0, width*U, height*U), elements)
    for axis, dim, center, span in (("left", "width", half, width/2), ("top", "height", 360, height/2)):
        edge = {"op": "-", "args": [center, scaled(span)]}
        if outcast and axis == "top":
            edge = {"op": "-", "args": [edge, scaled(10)]}
        doc.bind(prefix + "." + axis, frame["id"], axis, edge)
        doc.bind(prefix + "." + dim, frame["id"], dim, scaled(2*span))
    # Both MP menus set popup as well as outOfBoundsClick. Menu_HandleKey
    # tests WINDOW_POPUP first, so an outside click cannot confirm or dismiss.
    modal = group(panel, dict(FULL), [frame], modal={"initialFocus": prefix + "-done" if advanced else "quick-bot1",
                                                    "back": "advancedDone" if advanced else "quickBotsBack"})
    show_when(doc, modal, visible)
    return modal


def quick_bots(doc, visible, box, ink):

    elements = []
    for ident, shader, bounds in (("quick-frame", "menu_box_ingame", FULL),
                                  ("quick-strip", "menu_blendbox", box(55, 5, 330, 16))):
        elements.append(picture(ident, "", {**bounds, "pointer-events": keyword("none")}, fit="fill"))
        doc.bind(ident + ".art", ident, "image", {"op": "select", "args": [
            visible, "q4-decl/jk3/controls/" + shader, ""]})
    elements.append(group("quick-border", {**FULL, "box-sizing": keyword("border-box"), "border-width": length(3*U),
                                           "border-color": colour([.265, .824, .886, .25]), "pointer-events": keyword("none")}))
    elements.append(ink("quick-title", box(55, 4, 330, 18), 14, [1, 1, 1, 1], state="create.draft.quickTitle"))
    for slot in range(1, 17):
        name = f"quick-bot{slot}"
        key = f"create.draft{slot}"
        tint = [.65, .65, 1, 1] if slot % 2 else [1, .2, .2, 1]
        number_ink = ink(name + "-number", box(0, -4, SLOT_NUMBER_WIDTH, 20, 196, 20), 14, tint, state=key + ".number")
        bot = ink(name + "-name", box(SLOT_NUMBER_WIDTH, -4, 196-SLOT_NUMBER_WIDTH, 20, 196, 20), 14, tint, state=key)
        bot["properties"]["text-align"] = keyword("left")
        opened = {"op": ">=", "args": [{"state": "create.maxplayers"}, slot]}
        doc.bind(name + ".color", bot["id"], "color",
                 [{"op": "select", "args": [opened, c, c*.5]} for c in tint[:3]] + [1])
        elements.append(quick_bot_button(doc, name, f"draft{slot}Next", group(name + "-ink", FULL, [number_ink, bot]),
                                         box(-20, -4, 250, 28, 196, 20),
                                         box(20 if slot <= 8 else 220, 55 + (slot-1)%8*20, 196, 20), visible, slot=slot))
    # quickbots.menu positions descriptions in screen coordinates (320,380).
    # The retained detail subject follows the pointer or keyboard focus.
    for index in (1, 2):
        hint = ink(f"quick-hint{index}", box(5, 300, 430, 50), 14, [1, .682, 0, 1],
                   state=f"create.draft.quickHint{index}")
        hint["properties"]["white-space"] = keyword("normal")
        show_when(doc, hint, {"op": "==", "args": [{"state": "quickBots.detail"}, index]})
        elements.append(hint)
    done = ink("quick-done-label", FULL, 20, [1, .682, 0, 1], key="#str_42926")
    elements.append(quick_bot_button(doc, "quick-done", "quickBotsDone", done, box(-10, -2, 200, 34, 160, 30),
                                     box(140, 352, 160, 30), visible))
    return elements


def advanced_rules(doc, visible, box, ink, outcast):
    """Use the authored frame, split columns and invisible rows for each release."""

    page = "outcast" if outcast else "advanced"
    material = "q4-decl/jk2/controls/" if outcast else "q4-decl/jk3/controls/"
    sky = [1, 1, 1, 1] if outcast else [.549, .854, 1, 1]
    accent = [.235, .882, .847, 1] if outcast else [1, .682, 0, 1]
    result = []

    def art(suffix, bounds, shader):
        ident = page + "-" + suffix
        result.append(picture(ident, "", {**bounds, "pointer-events": keyword("none")}, fit="fill"))
        doc.bind(ident + ".art", ident, "image", {"op": "select", "args": [visible, material + shader, ""]})

    if outcast:
        art("frame", FULL, "menu_box_ingame")
    else:
        # Academy's filled background extends below the click bounds.
        result.append(group("advanced-fill", {**box(0, 0, 560, 420), "box-sizing": keyword("border-box"),
                      "border-width": length(U), "border-color": colour([0, 0, .6, 1]),
                      "background-color": colour([0, 0, .4, .95]), "pointer-events": keyword("none")}))
        for n, (key, x, y) in enumerate(((5, 5, 35), (6, 5, 205), (4, 285, 35), (7, 285, 205))):
            result.append(ink(f"advanced-heading{n}", box(x, y-2, 280, 20), 16, sky, state=f"create.draft.advanced{key}"))
    title_x = 5 if outcast else 115
    art("strip", box(title_x, 5, 330, 16), "menu_blendbox")
    result.append(ink(page + "-title", box(title_x, 4, 330, 18), 14, sky, state="create.draft.advanced4"))

    def description(ident, detail, state):
        hint = ink(ident + "-hint", box(5, 238, 330, 30) if outcast else box(5, 376, 550, 40),
                   13 if outcast else 14, accent, state=state)
        hint["properties"]["white-space"] = keyword("normal")
        show_when(doc, hint, {"op": "==", "args": [{"state": "quickBots.detail"}, detail]})
        result.append(hint)

    # Keep authored gaps and mutually exclusive rows in their original places.
    positions = (("friendly", 55), ("saberonly", 75), ("challenge", 95), ("mastery", 115), ("disable", 135),
                 ("dualpowers", 135), ("saberlock", 175), ("jointeam", 225), ("alignment", 285))
    server = (("rotation", 55), ("allowvote", 75), ("dedicated", 95), ("password", 115), ("pure", 225),
              ("download", 245), ("minping", 265), ("maxping", 285), ("maxrate", 305), ("reconnect", 325))
    if outcast:
        positions = (("friendlysaber", 40), ("jointeam", 60), ("pure", 80), ("download", 100), ("saberlock", 120),
                     ("minping", 140), ("maxping", 160), ("maxrate", 180))
        server = ()
    extras = ("friendly", "saberonly", "saberlock", "jointeam", "allowvote", "dedicated", "password",
              "pure", "download", "minping", "maxping", "maxrate", "reconnect", "friendlysaber")
    for n, (name, y) in enumerate(positions + server):
        ident, prefix = page + "-" + name, "create.draft." + name
        active = {"state": prefix + "Available"}
        if name in extras and name not in ("friendly", "saberonly", "allowvote"):
            doc.state[prefix + "Available"] = {"type": "boolean", "initial": False}
            for part in ("Label", "Value", "Hint"):
                doc.state[prefix + part] = {"type": "string", "initial": ""}
        unsupported = name == "download"
        tint = [.5, .5, .5, 1] if unsupported else [1, 1, 1, 1]
        span, split, dy = (320, 190, -3) if outcast else (280, 130 if name == "password" else 165, 0)
        x = 10 if outcast else 5 if n < len(positions) else 285
        rect = box(x, y, span, 20)
        prompt = ink(ident + "-prompt", box(0, dy, split, 20, span, 20), 14, tint, state=prefix + "Label")
        prompt["properties"]["text-align"] = keyword("right")
        if unsupported:
            row = group(ident, {**rect, "pointer-events": keyword("none")}, [prompt])
        else:
            glow = picture(ident + "-glow", "", {**FULL, "opacity": number(0), "pointer-events": keyword("none")}, fit="fill")
            doc.bind(ident + ".art", glow["id"], "image", {"op": "select", "args": [
                visible, material + "menu_blendbox", ""]})
            states = doc.states(ident, {mode: [(glow["id"], "opacity", number(0 if mode in ("default", "disabled") else 1))]
                                        for mode in ("default", "disabled", "hover", "focus", "pressed")})
            detail = 20 + n
            if name in ("password", "maxrate", "minping", "maxping", "reconnect"):
                row = advanced_field(doc, name, ident, states, rect, glow, prompt, span, split, dy, box)
                row["control"]["detail"] = detail
            else:
                value = ink(ident + "-value", box(split+4, dy, span-split-4, 20, span, 20), 14, tint, state=prefix + "Value")
                value["properties"]["text-align"] = keyword("left")
                event = "arena" + name.capitalize()
                if name in extras and name not in ("friendly", "saberonly", "allowvote"):
                    doc.events[event] = [{"op": "setState", "values": {"create.slot": 29 + extras.index(name)}},
                                         {"op": "action", "action": "createDraft"}]
                right = "onRightClick::arena-" + name
                doc.events["onRightClick::" + ident] = [{"op": "call", "event": right if right in doc.events else event}]
                row = group(ident, rect, [glow, prompt, value], control={"role": "button", "states": states,
                            "detail": detail, "event": event, "label": "#str_42501"})
            description(ident, detail, prefix + "Hint")
        show_when(doc, row, active)
        result.append(row)
    done = ink(page + "-done-label", FULL, 20, [.65, .65, 1, 1] if outcast else accent, state="create.draft.advanced2")
    button = quick_bot_button(doc, page + "-done", "advancedDone", done,
                              FULL if outcast else box(-10, -2, 200, 34, 160, 30),
                              box(100, 267, 140, 30) if outcast else box(200, 352, 160, 30), visible)
    button["control"]["detail"] = 40
    result.append(button)
    description(page + "-done", 40, "create.draft.advanced3")
    return result


def advanced_field(doc, name, ident, states, rect, glow, prompt, span, split, dy, box):
    # Reuse native masked edit and numeric entry, including selection and validation.
    if name == "password":
        doc.events["advancedPassword"] = [{"op": "setState", "values": {"create.slot": 35}},
                                          {"op": "action", "action": "createDraft"}]
        row = text_row(doc, ident, "#str_233850", span*U, split*U, "create.password", "advancedPassword", 8,
                       20*U, allow_empty=True, masked=True, caption=False, feedback=states)
    else:
        # Both menus cap challenge ping and reconnect at four digits.
        # Preserve the SDK's minimum reconnect interval.
        field, slot, minimum, maximum = {
            "minping": ("minping", 38, 0, 9999), "maxping": ("maxping", 39, 0, 9999),
            "maxrate": ("rate", 40, 1, 999999), "reconnect": ("reconnect", 41, 2, 9999)
        }[name]
        key, event, action = "create.draft." + field, "advanced" + field.capitalize(), "enter.advanced-" + field
        doc.state[key] = {"type": "number", "initial": minimum}
        doc.events[event] = [{"op": "setState", "values": {"create.slot": slot}},
                             {"op": "action", "action": "createDraft"}]
        doc.actions[action] = {"input": "number", "operation": "ui.state.set",
            "arguments": {"key": key, "value": {"input": "value"}, "event": event}}
        row = match_number_row(doc, ident, "#str_233844", span*U, split*U, value={"state": key},
                               action=action, minimum=minimum, maximum=maximum, message="#str_43104",
                               feedback=states, row_h=20*U)
    viewport, validation = row["children"][-2:]
    viewport["children"].pop(0)
    viewport["properties"] = {**box(split, dy, span - split, 20, span, 20),
                              "overflow": keyword("hidden"), "display": keyword("block")}
    row["children"] = [glow, prompt, viewport, validation]
    row["properties"] = rect
    return row


def arena_draft(doc: Document, width: float) -> dict:
    """Raven createserver.menu uses eight paired blue/red team members."""

    doc.session("createDraft", "createDraft")
    doc.session("createArenaButton", "createArenaButton")
    doc.state["create.slot"] = {"type": "number", "initial": 0}
    doc.state["create.draft.art"] = {"type": "string", "initial": ""}
    doc.state["create.draft.quick"] = {"type": "boolean", "initial": False}
    doc.state["create.draft.quickTitle"] = {"type": "string", "initial": ""}
    doc.state["create.draft.quickOpen"] = {"type": "string", "initial": ""}
    doc.state["quickBots.detail"] = {"type": "number", "initial": -1}
    doc.detail = {"state": "quickBots.detail", "none": -1}
    for index in range(3):
        doc.state[f"create.draft.quickHint{index}"] = {"type": "string", "initial": ""}
    for key in ("create.draft", "create.draft.academy"):
        doc.state[key] = {"type": "boolean", "initial": False}
    cells = []
    # Outcast puts all sixteen entries down the right. Academy moves the
    # first eight to x=207 and starts again at y=55 for the second column.
    unit = width / 429
    h = 20 * unit
    academy = {"state": "create.draft.academy"}
    # createserver.menu places the paired Academy rows inside a blue 429x192
    # window. Center Outcast's single 200x370 window in the available column.
    jo_left = (width - 200 * unit) / 2
    frame = picture("arena-window-jo", "", {
        **absolute(left=jo_left, top=0, width=200*unit, height=370*unit),
        "pointer-events": keyword("none")}, fit="fill")
    doc.bind("arena-window-jo.image", "arena-window-jo", "image", {"op": "select", "args": [
        {"op": "&&", "args": [{"state": "create.draft"}, {"op": "!", "args": [academy]}]},
        "q4-decl/jk2/controls/menu_box_mp", ""]})
    window = group("arena-window-ja", {
        **absolute(left=0, top=0, width=width, height=192*unit), "pointer-events": keyword("none"),
        "box-sizing": keyword("border-box"), "border-width": length(unit),
        "border-color": colour([0, 0, .6, 1]), "background-color": colour([0, 0, .6, .5])}, [])
    show_when(doc, window, academy)
    show_when(doc, frame, {"op": "!", "args": [academy]})
    cells.extend([frame, window])
    # Reuse the vacant half of the Academy difficulty row for Select Bots.
    quick = {"state": "create.draft.quick"}
    caption = label("quick-select-label", PLACEHOLDER, {**FULL, **typeface("profont", 15*unit, h, [1, .682, 0, 1]),
                    "text-align": keyword("center"), "white-space": keyword("nowrap"), "pointer-events": keyword("none")})
    doc.bind("quick-select.text", caption["id"], "text", {"state": "create.draft.quickOpen"})
    select = quick_bot_button(doc, "quick-select", "quickBotsShow", caption, absolute(-5*unit, -3*unit, 210*unit, 30*unit),
                              absolute(3*unit, 165*unit, 196*unit, h), quick)
    show_when(doc, select, quick)
    cells.append(select)
    hint = label("quick-hint0", PLACEHOLDER, {**absolute(0, 192*unit, width, h),
                 **typeface("profont", 14*unit, h, [1, .682, 0, 1]), "text-align": keyword("center"),
                 "white-space": keyword("nowrap"), "overflow": keyword("hidden"), "pointer-events": keyword("none")})
    # createserver.menu uses the same slot description as the popup.
    select_hot = {"op": "==", "args": [{"state": "quickBots.detail"}, 0]}
    row_hot = {"op": "==", "args": [{"state": "quickBots.detail"}, 3]}
    doc.bind("quick-hint0.text", hint["id"], "text", {"op": "select", "args": [
        select_hot, {"state": "create.draft.quickHint0"}, {"state": "create.draft.quickHint1"}]})
    show_when(doc, hint, {"op": "&&", "args": [quick, {"op": "||", "args": [select_hot, row_hot]}]})
    cells.append(hint)
    doc.state["create.draft.skill"] = {"type": "boolean", "initial": False}
    # UI_SKILL is 24 units tall, immediately under Academy's two columns.
    # Outcast leaves ten units after its sixteenth row.
    doc.bind("arena-draft.height", "arena-draft", "height", {"op": "select", "args": [
        academy, {"op": "select", "args": [quick, 212*unit, 192*unit]}, 370*unit]})
    for slot in range(1, 18):
        skill = slot == 17
        w = unit * (175 if skill else 196)
        height = h * 1.2 if skill else h
        # Both menus give UI_SKILL a 10-unit prefix, half the numbered
        # slot prefix. Keep the extra reverse control within that margin.
        prefix = (10 if skill else 20) * unit
        key = "create.draft.level" if skill else f"create.draft{slot}"
        doc.state[key] = {"type": "string", "initial": ""}
        enabled = "create.draft.skill" if skill else key + ".enabled"
        if not skill:
            doc.state[enabled] = {"type": "boolean", "initial": False}
        tint = [0.65, 0.65, 1, 1] if slot % 2 else [1, 0.2, 0.2, 1]
        buttons = []
        # Split the reverse click into its own focusable target for keyboard and pad.
        for back in (True, False):
            ident = f"arena-{slot}-" + ("prev" if back else "next")
            event = f"draft{slot}" + ("Prev" if back else "Next")
            doc.events[event] = [{"op": "setState", "values": {"create.slot": -slot if back else slot}},
                                 {"op": "action", "action": "createDraft"}]
            # UI_TeamMember_HandleKey and UI_Skill_HandleKey both wrap
            # backwards on mouse two, anywhere in the active item.
            doc.events["onRightClick::" + ident] = [{"op": "call", "event": f"draft{slot}Prev"}]
            wash = ident + "-wash"
            # Both targets light the same full frame. In createserver.menu
            # Academy's difficultyfieldButton starts 25 units before its field.
            x = 0 if back else -prefix
            layer = picture(wash, "_white", {**absolute(left=x, top=0, width=w, height=height),
                                              "opacity": number(0), "pointer-events": keyword("none")}, fit="fill")
            art = {"state": "create.draft.art"}
            if skill:
                doc.bind(wash + ".left", wash, "left", {"op": "select", "args": [academy, x - 25*h/20, x]})
                art = {"op": "select", "args": [academy, art, "q4-decl/jk2/controls/menu_blendbox3"]}
            doc.bind(wash + ".image", wash, "image", art)
            states = doc.states(ident, {state: [(wash, "opacity", number(alpha))] for state, alpha in
                                        [("default", 0), ("disabled", 0), ("hover", 1), ("focus", 1), ("pressed", 1)]})
            if back and not skill:
                doc.state[key + ".number"] = {"type": "string", "initial": ""}
                ink = label(ident + "-number", PLACEHOLDER, {
                    **FULL, **typeface("lowpixel", h * .76, h, tint),
                    "white-space": keyword("nowrap"), "pointer-events": keyword("none")})
                doc.bind(ident + ".number", ident + "-number", "text", {"state": key + ".number"})
            elif back:
                ink = vector(ident + "-arrow", FULL, [path("arrow", [(prefix*.75, h*.3), (prefix*.25, h*.5), (prefix*.75, h*.7)], fill=solid(tint))])
            else:
                ink = label(ident + "-name", PLACEHOLDER, {**FULL, **typeface("lowpixel", h * .76, h, tint),
                            "white-space": keyword("nowrap"), "overflow": keyword("hidden"), "pointer-events": keyword("none")})
                doc.bind(ident + ".text", ident + "-name", "text", {"state": key})
                if skill:
                    doc.bind(ident + ".tint", ident + "-name", "color", [
                        {"op": "select", "args": [academy, value, 1]} for value in (.615, .615, .956, 1)])
            doc.bind(ident + ".enabled", ident, "enabled", {"state": enabled})
            if not skill or not back:
                ink["properties"].update(absolute(left=0, top=-4*unit, width=prefix if back else w-prefix, height=h))
                if skill:
                    doc.bind(ident + ".baseline", ink["id"], "top", {"op": "select", "args": [academy, 2*unit, -4*unit]})
            buttons.append(group(ident, absolute(left=0 if back else prefix, top=0, width=prefix if back else w-prefix, height=height),
                                 [layer, ink], control={"role": "button", "label": "#str_42885" if back else "#str_42886",
                                                        "event": event, "states": states}))
            if not skill:
                buttons[-1]["control"]["detail"] = 3
        cell = f"arena-{slot}"
        doc.bind(cell + ".left", cell, "left", {"op": "select", "args": [
            academy, (3 if slot <= 8 else 231)*unit, jo_left + 2*unit]})
        if skill:
            row = group(cell, absolute(left=231*unit, top=165*unit, width=w, height=height), buttons)
            doc.bind(cell + ".top", cell, "top", {"op": "select", "args": [academy, 165*unit, 335*unit]})
            show_when(doc, row, {"state": enabled})
            cells.append(row)
            continue
        # UI_DrawTeamMember darkens only the ink. Fading the entire row
        # makes closed seats translucent over the animated menu artwork.
        opened = {"op": ">=", "args": [{"state": "create.maxplayers"}, slot]}
        ink_color = [{"op": "select", "args": [opened, c, {"op": "select", "args": [
            academy, c * .5, c * .2]}]} for c in tint[:3]] + [1]
        doc.bind(cell + ".ink", cell + "-next-name", "color", ink_color)
        if slot > 8:
            doc.bind(cell + ".top", cell, "top", {"op": "select", "args": [academy, (slot-9)*h + 5*unit, (slot-1)*h + 5*unit]})
        cells.append(group(cell, {**absolute(left=jo_left + 2*unit, top=(slot-1)*h + 5*unit, width=w, height=h),
                                  "opacity": number(1)}, buttons))
    return group("arena-draft", {"position": keyword("relative"), "width": length(width),
                                 "height": length(h*8), "flex-shrink": number(0)}, cells)


def arena_number_fields(doc: Document, width: float, row_h: float, rows: list, by_state: dict, wins: dict) -> None:
    """Keep the original mode gates and the session's validated actions on both layouts."""

    doc.state["create.draft.numeric"] = {"type": "boolean", "initial": False}
    enabled = {"state": "create.draft.numeric"}
    academy = {"state": "create.draft.academy"}

    def choose(a, b):
        return {"op": "select", "args": [academy, a, b]}

    fields = [entry for entry in SETTINGS if entry[0] in ("maxplayers", "bots", "fraglimit", "capturelimit", "timelimit")]
    fields.append(("wins", "enter.arena-wins", "#str_41404", "number", 0, 100, "#str_233853"))
    for state, action, key, _, minimum, maximum, message in fields:
        original = wins if state == "wins" else by_state[state]
        display = next(b for b in doc.bindings if b["node"] == original["id"] and b["property"] == "display")
        gate = display["value"]
        display["value"] = {"op": "select", "args": [enabled, "none", gate]}
        ident = "jk-limit-" + state
        caption = "create.draft." + ("win" if state == "wins" else state) + "Label"
        if state != "wins":
            doc.state[caption] = {"type": "string", "initial": ""}
        # ITEM_TYPE_NUMERICFIELD uses a right-aligned prompt, with the
        # editable value immediately to its right. Keep the 640-wide ratios.
        split = choose(width * 145 / 180, width * 150 / 221)
        wash = picture(ident + "-glow", "", {**FULL, "opacity": number(0), "pointer-events": keyword("none")}, fit="fill")
        doc.bind(ident + ".art", wash["id"], "image", {"op": "select", "args": [
            enabled, {"state": "create.draft.art"}, ""]})
        feedback = doc.states(ident, {mode: [(wash["id"], "opacity", number(0 if mode in ("default", "disabled") else 1))]
                                     for mode in ("default", "disabled", "hover", "focus", "pressed")})
        value = {"state": "create.draft.wins" if state == "wins" else "create." + state}
        row = match_number_row(doc, ident, key, width, width * .75, value=value, action=action, feedback=feedback,
                               minimum=minimum, maximum=maximum, message=message or (
                                   "#str_231126" if state == "maxplayers" else "#str_43104"), row_h=row_h)
        viewport, validation = row["children"][-2:]
        viewport["children"].pop(0)  # The original field has no inset plate.
        viewport["properties"].pop("right", None)
        doc.bind(ident + ".left", viewport["id"], "left", {"op": "+", "args": [split, 5]})
        doc.bind(ident + ".width", viewport["id"], "width", {"op": "-", "args": [width - 5, split]})
        prompt = label(ident + "-prompt", key, {**absolute(0, 0, width, row_h),
                       **typeface("profont", 15, row_h, [1, 1, 1, 1]), "text-align": keyword("right"),
                       "overflow": keyword("hidden"), "white-space": keyword("nowrap"), "pointer-events": keyword("none")})
        doc.bind(ident + ".prompt", prompt["id"], "text", {"state": caption})
        doc.bind(ident + ".align", prompt["id"], "width", split)
        text = next(child for child in viewport["children"] if child["id"] == ident + "-text")
        text["properties"].update(typeface("profont", 15, row_h - 4, [1, 1, 1, 1]))
        for node in (prompt, text):
            doc.bind(node["id"] + ".ink", node["id"], "color", [choose(c, 1) for c in (.615, .615, .956)] + [1])
        row["children"] = [wash, prompt, viewport, validation]
        doc.bind(ident + ".show", ident, "display", {"op": "select", "args": [enabled, gate, "none"]})
        rows.insert(rows.index(original) + 1, row)


def arena_limits(doc: Document, width: float, value_x: float, row_h: float, rows: list, by_state: dict, match: dict) -> None:
    """The arena replaces the frag field for Duel, and the bot field for Siege."""
    for key in ("duel", "siege", "switchAvailable"):
        doc.state["create.draft." + key] = {"type": "boolean", "initial": False}
    for key in ("winLabel", "switchLabel", "switchValue", "switchHint"):
        doc.state["create.draft." + key] = {"type": "string", "initial": ""}
    duel = {"state": "create.draft.duel"}
    siege = {"state": "create.draft.siege"}
    for state, hidden in (("fraglimit", {"op": "||", "args": [duel, siege]}), ("capturelimit", siege),
                          ("timelimit", {"op": "||", "args": [siege, {"op": "&&", "args": [
                              duel, {"state": "create.draft.academy"}]}]}), ("bots", siege)):
        binding = next(item for item in doc.bindings if item["node"] == by_state[state]["id"] and item["property"] == "display")
        binding["value"] = {"op": "select", "args": [hidden, "none", binding["value"]]}
    for event, slot in (("arenaWins", 18), ("arenaSwitch", 19), ("arenaDuelMode", 20)):
        doc.events[event] = [{"op": "setState", "values": {"create.slot": slot}}, {"op": "action", "action": "createDraft"}]
    # duel_fraglimit counts wins. The native scoreboard carries at most 100.
    key = "create.draft.wins"
    doc.state[key] = {"type": "number", "initial": 10}
    doc.actions["enter.arena-wins"] = {"input": "number", "operation": "ui.state.set",
                                      "arguments": {"key": key, "value": {"input": "value"}, "event": "arenaWins"}}
    wins = match_number_row(doc, "arena-wins", "#str_41404", width, value_x, value={"state": key},
                            action="enter.arena-wins", minimum=0, maximum=100, message="#str_233853", row_h=row_h)
    doc.bind("arena-wins.caption", "arena-wins-label", "text", {"state": "create.draft.winLabel"})
    stack_row(doc, wins, width, value_x, row_h)
    show_when(doc, wins, {"op": "&&", "args": [match, duel]})
    rows.insert(rows.index(by_state["fraglimit"]) + 1, wins)

    # Academy createserver.menu uses a right aligned prompt and an adjacent
    # Yes/No ownerdraw. Keep its 145:35 split within the host column.
    doc.state["create.draft.duelChoice"] = {"type": "boolean", "initial": False}
    mode = {"state": "create.draft.duelChoice"}
    # Both Duel entries share Q4's native match type. Expose the actual
    # Academy ownerdraw selection directly above the Duel win limit.
    glow = picture("arena-duel-glow", "", {**FULL, "opacity": number(0), "pointer-events": keyword("none")}, fit="fill")
    doc.bind("arena-duel.art", glow["id"], "image", {"op": "select", "args": [mode, {"state": "create.draft.art"}, ""]})
    pieces = [glow]
    for part, left, align in (("Prompt", 0, "right"), ("Mode", width/2 + 3, "left")):
        key = "create.draft.duel" + part
        doc.state[key] = {"type": "string", "initial": ""}
        ident = "arena-duel-" + part.lower()
        pieces.append(label(ident, PLACEHOLDER, {**absolute(left, 0, width/2 - 3, row_h),
                            **typeface("profont", 15, row_h, [.615, .615, .956, 1]), "text-align": keyword(align),
                            "white-space": keyword("nowrap"), "pointer-events": keyword("none"), "overflow": keyword("hidden")}))
        doc.bind(ident + ".text", ident, "text", {"state": key})
    feedback = doc.states("arena-duel", {kind: [(glow["id"], "opacity", number(opacity))] for kind, opacity in
                          (("default", 0), ("disabled", 0), ("hover", 1), ("focus", 1), ("pressed", 1))})
    choice = group("arena-duel", {"position": keyword("relative"), "width": length(width), "height": length(row_h),
                   "flex-shrink": number(0)}, pieces,
                   control={"role": "button", "event": "arenaDuelMode", "label": "#str_233800", "states": feedback})
    doc.events["onRightClick::arena-duel"] = [{"op": "call", "event": "arenaDuelMode"}]
    show_when(doc, choice, {"op": "&&", "args": [match, mode]})
    rows.insert(rows.index(wins), choice)
    # Outcast puts each choice on its General Rules page. Academy moves
    # challenge and team alignment to Advanced, using a wider value field.
    hints = []
    doc.state["create.draft.advanced"] = {"type": "boolean", "initial": False}
    for n in range(8):
        doc.state[f"create.draft.advanced{n}"] = {"type": "string", "initial": ""}
    advanced = {"state": "create.draft.advanced"}
    host_rows = {}
    available = {"state": "create.draft.switchAvailable"}
    for index, name in enumerate(("switch", "challenge", "alignment", "holocrons", "balance",
                                  "rotation", "mastery", "disable", "dualpowers", "friendly", "saberonly", "allowvote",
                                  "dedicated", "dowarmup", "warmuptime", "password")):
        ident = "arena-" + name
        prefix = "create.draft." + name
        event = "arena" + name.capitalize()
        detail = 4 + index
        if index:
            doc.state[prefix + "Available"] = {"type": "boolean", "initial": False}
            for part in ("Label", "Value", "Hint"):
                doc.state[prefix + part] = {"type": "string", "initial": ""}
            slot = {"allowvote": 33, "dedicated": 34, "dowarmup": 43, "warmuptime": 44, "password": 35}.get(name, 20 + index)
            doc.events[event] = [{"op": "setState", "values": {"create.slot": slot}},
                                 {"op": "action", "action": "createDraft"}]
        active = {"state": prefix + "Available"}
        if name not in ("switch", "balance"):
            hidden = {"op": "&&", "args": [advanced, {"state": "create.draft.academy"}]}
            active = {"op": "&&", "args": [active, {"op": "!", "args": [hidden]}]}
        if index:
            available = {"op": "||", "args": [available, active]}
        glow = picture(ident + "-glow", "", {**absolute(0, 0, width, row_h), "opacity": number(0),
                                             "pointer-events": keyword("none")}, fit="fill")
        doc.bind(ident + ".art", glow["id"], "image", {"op": "select", "args": [
            active, {"state": "create.draft.art"}, ""]})
        children = [glow]
        edit = name in ("warmuptime", "password")
        for part, align in (("Label", "right"), ("Value", "left")):
            if edit and part == "Value":
                continue
            key = ident + "-" + part.lower()
            left = part == "Label"
            # Right alignment ends at textalignx in each authored row.
            def geometry(prompt, total):
                return (0, width * prompt / total) if left else (width * (prompt+4) / total, width * (total-prompt-4) / total)
            x, span = geometry(100 if name == "password" else 120 if name == "mastery" else 150, 221) if index else geometry(145, 180)
            children.append(label(key, PLACEHOLDER, {**absolute(x, 0, span, row_h),
                                  **typeface("profont", 15, row_h, [.615, .615, .956, 1]), "text-align": keyword(align),
                                  "white-space": keyword("nowrap"), "pointer-events": keyword("none"), "overflow": keyword("hidden")}))
            if index:
                ax, aw = geometry(145, 180) if name == "balance" else geometry(165, 280)
                for prop, jo, ja in (("left", x, ax), ("width", span, aw)):
                    if jo != ja:
                        doc.bind(key + "." + prop, key, prop, {"op": "select", "args": [
                            {"state": "create.draft.academy"}, ja, jo]})
            doc.bind(key + ".text", key, "text", {"state": prefix + part})
        states = doc.states(ident, {kind: [(glow["id"], "opacity", number(opacity))] for kind, opacity in
                             (("default", 0), ("disabled", 0), ("hover", 1), ("focus", 1), ("pressed", 1))})
        if edit:
            if name == "password":
                button = text_row(doc, ident, "#str_233850", width, width*100/221, "create.password", event,
                                  8, row_h, allow_empty=True, masked=True, caption=False, feedback=states)
            else:
                key = "create.draft.seconds"
                doc.state[key] = {"type": "number", "initial": 10}
                doc.actions["enter.arena-seconds"] = {"input": "number", "operation": "ui.state.set",
                    "arguments": {"key": key, "value": {"input": "value"}, "event": event}}
                button = match_number_row(doc, ident, "#str_233806", width, width*150/221, value={"state": key},
                                          action="enter.arena-seconds", minimum=4, maximum=3600,
                                          message="#str_43104", feedback=states, row_h=row_h)
            viewport, validation = button["children"][-2:]
            viewport["children"].pop(0)
            button["children"] = [*children, viewport, validation]
            button["control"]["detail"] = detail
        else:
            button = group(ident, absolute(0, 0, width, row_h), children,
                           control={"role": "button", "event": event, "detail": detail, "label": "#str_42501", "states": states})
            doc.events["onRightClick::" + ident] = ([
                {"op": "setState", "values": {"create.slot": -(20 + index)}}, {"op": "action", "action": "createDraft"}
            ] if name in ("holocrons", "mastery", "dualpowers") else [{"op": "call", "event": event}])
        hint = label(ident + "-hint", PLACEHOLDER, {**absolute(0, 0, width, row_h*2),
                     **typeface("profont", 14, 16, [1, .682, 0, 1]), "text-align": keyword("center"),
                     "white-space": keyword("normal"), "pointer-events": keyword("none"), "overflow": keyword("hidden")})
        doc.bind(ident + ".description", hint["id"], "text", {"state": prefix + "Hint"})
        show_when(doc, hint, {"op": "&&", "args": [active, {"op": "==", "args": [{"state": "quickBots.detail"}, detail]}]})
        hints.append(hint)
        row = group(ident + "-row", {"position": keyword("relative"), "width": length(width),
                    "height": length(row_h), "flex-shrink": number(0)}, [button])
        show_when(doc, row, {"op": "&&", "args": [match, active]})
        host_rows[name] = row
    # Retail descText uses a single fixed baseline for the entire menu.
    # Keep one shared two-line area so focusing a row never moves the list.
    opener = label("advanced-open-caption", PLACEHOLDER, {**FULL, **typeface("profont", 18, row_h, [1, .682, 0, 1]),
                   "text-align": keyword("center"), "pointer-events": keyword("none")})
    doc.bind("advanced-open.text", opener["id"], "text", {"state": "create.draft.advanced0"})
    launch = quick_bot_button(doc, "advanced-open", "advancedShow", opener, FULL, absolute(0, 0, width, row_h), advanced)
    doc.bind("advanced-open.color", opener["id"], "color", [
        {"op": "select", "args": [{"state": "create.draft.academy"}, a, b]} for a, b in zip((1, .682, 0), (.65, .65, 1))] + [1])
    launch["control"]["detail"] = 41
    launcher = group("advanced-launch", {"position": keyword("relative"), "width": length(width),
                     "height": length(row_h), "flex-shrink": number(0)}, [launch])
    show_when(doc, launcher, {"op": "&&", "args": [match, advanced]})
    hint = label("advanced-open-hint", PLACEHOLDER, {**absolute(0, 0, width, row_h*2),
                 **typeface("profont", 14, 16, [1, .682, 0, 1]), "text-align": keyword("center"),
                 "white-space": keyword("normal"), "pointer-events": keyword("none"), "overflow": keyword("hidden")})
    doc.bind("advanced-open.hint", hint["id"], "text", {"state": "create.draft.advanced1"})
    show_when(doc, hint, {"op": "&&", "args": [advanced, {"op": "==", "args": [{"state": "quickBots.detail"}, 41]}]})
    hints.append(hint)
    available = {"op": "||", "args": [advanced, available]}
    help_row = group("arena-rule-description", {"position": keyword("relative"), "width": length(width),
                     "height": length(row_h*2), "flex-shrink": number(0)}, hints)
    show_when(doc, help_row, {"op": "&&", "args": [match, available]})
    start = rows.index(by_state["bots"]) + 1
    order = ("switch", "friendly", "holocrons", "saberonly", "challenge", "mastery", "disable",
             "dualpowers", "alignment", "balance", "rotation", "dowarmup", "warmuptime", "allowvote",
             "dedicated", "password")
    rows[start:start] = [host_rows[name] for name in order] + [launcher, help_row]
    arena_number_fields(doc, width, row_h, rows, by_state, wins)


def _arena_layers(doc, panel, visible, academy):
    panel["properties"].pop("background-color", None)
    layers = []
    for backdrop, title in ((sky, academy), (outcast_sky, _not(academy))):
        image = backdrop(panel["id"] + "-sky" + str(len(layers)))
        image["properties"]["display"] = keyword("none")
        doc.bind(image["id"] + ".show", image["id"], "display", _sel(_and(visible, title), "block", "none"))
        layers.append(image)
    entrance(doc, panel, visible)
    return [*layers, panel]


def _choice_caption(name, key, props, tint, size, align):
    return label(name, f"#str_{key}", {**props, **typeface("profont", size, 24, tint),
                 "text-align": keyword(align), "white-space": keyword("nowrap"),
                 "overflow": keyword("hidden"), "pointer-events": keyword("none")})


def _mode_choice(doc, node, *, join=False):
    prefix = "join.jkMode" if join else "create.jkMode"
    count = 8 if join else 7
    doc.state[prefix + "Count"] = {"type": "number", "initial": 0}
    doc.state[prefix + "Index"] = {"type": "number", "initial": 0}
    for i in range(count):
        doc.state[prefix + str(i)] = {"type": "string", "initial": ""}
    choice = dropdown(doc, "arena-browser" if join else "host-panel", node["id"],
                      "jkJoinMode" if join else "jkHostMode",
                      [(_s(prefix + str(i)), i) for i in range(count)], _s(prefix + "Index"),
                      node["children"], _choice_caption, bounds=(60, 101) if join else (92, 144))
    control = node["control"]
    control.pop("event", None)
    control.update(choice, optionCount=_s(prefix + "Count"))


def _classic_host(doc: Document, visible: dict) -> dict:
    """Retail createserver.menu coordinates in the 640 by 480 menu space."""

    solo = _s("create.solo")
    rules = _s("create.soloRules")
    academy = _or(solo, _s("create.draft.academy"))
    for i in range(8):
        doc.state[f"create.soloLabel{i}"] = {"type": "string", "initial": ""}

    def solo_label(i):
        return _s(f"create.soloLabel{i}")
    for i in range(13):
        doc.state[f"create.host.label{i}"] = {"type": "string", "initial": ""}

    def caption(i):
        return _s(f"create.host.label{i}")

    def rect(x, y, w, h):
        return absolute(left=x*1.5, top=y*1.5, width=w*1.5, height=h*1.5)

    def geometry(ident, outcast, jedi, quick=None):
        for prop, jo, ja, q in zip(("left", "top", "width", "height"), outcast, jedi, quick or jedi):
            if jo != ja or q != ja:
                pos = _sel(academy, ja*1.5, jo*1.5)
                doc.bind(ident + "." + prop, ident, prop, _sel(solo, q*1.5, pos) if q != ja else pos)
        return rect(*outcast)

    def image(ident, jo, ja, props):
        node = picture(ident, "", {**props, "pointer-events": keyword("none")}, fit="fill")
        jo = "q4-decl/jk2/controls/" + jo if jo else ""
        ja = "q4-decl/jk3/controls/" + ja if ja else ""
        doc.bind(ident + ".image", ident, "image", _sel(visible, _sel(academy, ja, jo), ""))
        return node

    def text(ident, value, props, size=17, tint=(1, 1, 1, 1), align="center"):
        node = label(ident, PLACEHOLDER, {**props, **typeface("profont", size, size+5, list(tint)),
                     "display": keyword("block"), "text-align": keyword(align), "pointer-events": keyword("none"),
                     "white-space": keyword("nowrap"), "overflow": keyword("hidden"), "text-overflow": keyword("ellipsis")})
        doc.bind(ident + ".text", ident, "text", value)
        return node

    nodes = [
        image("host-center", "", "main_centerblue", rect(156, 154, 320, 240)),
        image("host-left", "", "menu_side_text", rect(0, 0, 160, 480)),
        image("host-right", "", "menu_side_text_right", rect(480, 0, 160, 480)),
    ]
    shared = nodes
    nodes = [
        image("host-band", "menu_blendbox", "menu_blendbox", rect(50, 4, 540, 16)),
        text("host-heading", caption(0), rect(50, 4, 540, 16), 19),
    ]

    def show(ident, condition):
        nodes[-1]["properties"]["display"] = keyword("none")
        doc.bind(ident + ".show", ident, "display", _sel(condition, "block", "none"))

    for i, bounds in enumerate([(2, 50, 200, 370), (204, 50, 227, 370), (433, 50, 200, 370)]):
        nodes.append(image(f"host-box{i}", "menu_box_mp", "", rect(*bounds)))
    for i, bounds in enumerate([(2, 50, 200, 192), (204, 50, 429, 192), (204, 244, 429, 178)]):
        ident = f"host-fill{i}"
        nodes.append(group(ident, {**rect(*bounds), "background-color": colour([0, 0, .35, .9])}, []))
        show(ident, academy)

    def button(ident, event, jo, ja, value, suffix=None, *, enabled=None, tint=None, prev=None):
        art = image(ident + "-art", "menu_blendbox3" if jo[3] < 30 else "menu_buttonback",
                    "menu_buttonback", {**FULL, "opacity": number(0)})
        controls = [art]
        split = 35 if ident in ("host-mode", "solo-mode") else 62 if suffix else 100
        props = {**absolute(left=0, top=3, bottom=0), "width": length(split, "%")}
        prompt = text(ident + "-prompt", value, props, 16 if jo[3] < 30 else 19, tint or [.65, .65, 1, 1])
        controls.append(prompt)
        if not tint:
            doc.bind(ident + ".tint", prompt["id"], "color", [_sel(academy, a, b) for a, b in
                     zip((1, .682, 0, 1), (.65, .65, 1, 1))])
        if suffix:
            controls.append(text(ident + "-value", suffix, {**absolute(top=3, right=0, bottom=0),
                                 "width": length(100-split, "%")}, 15))
        states = doc.states(ident, {mode: [(art["id"], "opacity", number(alpha))] for mode, alpha in
                              (("default", 0), ("disabled", 0), ("hover", 1), ("focus", 1), ("pressed", 1))})
        if enabled:
            doc.bind(ident + ".enabled", ident, "enabled", enabled)
            doc.bind(ident + ".opacity", ident, "opacity", _sel(enabled, 1, .42))
        if prev:
            doc.events["onRightClick::" + ident] = [{"op": "call", "event": prev}]
        nodes.append(group(ident, {**geometry(ident, jo, ja), "opacity": number(1)}, controls,
                           control={"role": "button", "label": PLACEHOLDER, "event": event, "states": states}))

    for tag, slot in (("hostNext", 45), ("hostPrev", -45)):
        doc.events[tag] = [{"op": "setState", "values": {"create.slot": slot}}, {"op": "action", "action": "createDraft"}]
    for key in ("filter", "mode"):
        doc.state["create.host."+key] = {"type": "number", "initial": 0}
    doc.state["create.host.outcast"] = {"type": "boolean", "initial": False}
    doc.state["create.host.modeLabel"] = {"type": "string", "initial": ""}
    has_selection = _and({"op": ">=", "args": [_s("create.map_selected"), 0]},
                    {"op": "<", "args": [_s("create.map_selected"), _s("create.map_count")]})
    button("host-mode", "hostNext", (10, 20, 300, 32), (5, 25, 255, 26), caption(1), prev="hostPrev")
    _mode_choice(doc, nodes[-1])
    button("host-view", "hostExtended", (574, 23, 60, 24), (574, 23, 60, 24), "#str_234133")

    def field(name, jo, ja, title, action, state, maximum, minimum=None, key="#str_200052", error=None, prefix="host-"):
        ident = prefix + name
        width = 1.5 * min(jo[2], ja[2])
        split = width * (.48 if minimum is None else .75)
        glow = image(ident + "-glow", "menu_blendbox3", "menu_blendbox", {**FULL, "opacity": number(0)})
        states = doc.states(ident, {mode: [(glow["id"], "opacity", number(int(mode in ("focus", "hover", "pressed"))))]
                                     for mode in ("default", "disabled", "hover", "focus", "pressed")})
        if minimum is None:
            secret = state == "create.password"
            row = text_row(doc, ident, key, width, split, state, action, maximum, 30, allow_empty=secret,
                           masked=secret, caption=False, color_escapes=not secret, feedback=states)
        else:
            # Give the transient error line room to extend across the adjacent column.
            row = match_number_row(doc, ident, key, 440, split, value=_s(state), action=action, feedback=states,
                                   minimum=minimum, maximum=maximum, message=error or "#str_43104", row_h=30)
        viewport, validation = row["children"][-2:]
        viewport["children"].pop(0)
        viewport["properties"].update({"width": length(width - split - 5)})
        viewport["properties"].pop("right", None)
        prompt = text(ident+"-caption", title, absolute(0, 3, split-4, 25), 15, (.65, .65, 1, 1), "right")
        row["children"] = [glow, prompt, viewport, validation]
        row["properties"].update(geometry(ident, jo, ja))
        nodes.append(row)

    field("name", (320, 20, 250, 30), (260, 25, 310, 26), caption(2), "nameEntered", "create.name", 32)
    for i, y in ((11, 55), (12, 155)):
        ident = f"host-section{i}"
        nodes.append(text(ident, caption(i), rect(10, y, 180, 20), 17, [1, .682, 0, 1]))
        show(ident, academy)
    positions = dict(maxplayers=(53, 95), timelimit=(73, 175), fraglimit=(93, 195),
                     capturelimit=(93, 195), wins=(93, 215), bots=(253, 75))
    entries = [item for item in SETTINGS if item[0] in positions]
    entries.append(("wins", "enter.arena-wins", "#str_41404", "number", 0, 100, "#str_233853"))
    for name, action, key, _, minimum, maximum, message in entries:
        jo, ja = positions[name]
        title = _s("create.draft." + ("win" if name == "wins" else name) + "Label")
        field(name, (207, jo, 221, 20), (10, ja, 180, 20), title, action,
              "create.draft.wins" if name == "wins" else "create."+name, maximum, minimum, key, message)
        # Reuse the same mode gates as Match without inheriting the extended tab selection.
        def gate(expr):
            if expr == _s("create.tab"):
                return 0
            if isinstance(expr, dict) and "args" in expr:
                return {**expr, "args": [gate(arg) for arg in expr["args"]]}
            return expr
        expr = next(b["value"] for b in doc.bindings if b["node"] == "jk-limit-"+name and b["property"] == "display")
        doc.bind("host-"+name+".show", "host-"+name, "display", gate(expr))
    for name, y in (("friendly", 113), ("holocrons", 113), ("saberonly", 133), ("challenge", 153),
                    ("mastery", 173), ("disable", 193), ("alignment", 213), ("balance", 233),
                    ("rotation", 273), ("dowarmup", 293), ("warmuptime", 313), ("allowvote", 333),
                    ("dedicated", 353), ("password", 393), ("switch", 75)):
        prefix = "create.draft." + name
        ident = "host-" + name
        bounds = (207, y, 221, 20)
        action = "arena" + name.capitalize()
        if name == "password":
            field(name, bounds, bounds, _s(prefix+"Label"), action, "create.password", 8, key="#str_233850")
        elif name == "warmuptime":
            field(name, bounds, bounds, _s(prefix+"Label"), "enter.arena-seconds", "create.draft.seconds", 3600, 4, "#str_233806")
        else:
            button(ident, action, bounds, (10, 115 if name=="balance" else 75, 180, 20),
                   _s(prefix+"Label"), _s(prefix+"Value"))
        show(ident, _and(_s(prefix+"Available"), True if name in ("balance", "switch") else _not(academy)))
    button("host-duel", "arenaDuelMode", (207, 373, 221, 20), (10, 135, 180, 20),
           _s("create.draft.duelPrompt"), _s("create.draft.duelMode"))
    show("host-duel", _and(_s("create.draft.duelChoice"), _eq(_s("create.host.modeLabel"), "")))

    for i in range(16):
        slot = i + 1
        ident = f"host-slot{slot}"
        key = f"create.draft{slot}"
        button(ident, f"draft{slot}Next", (435, 55+i*20, 196, 20), (207+228*(i//8), 55+20*(i%8), 196, 20),
               _s(key), enabled=_s(key+".enabled"), tint=[1,.25,.25,1] if i%2 else [.65,.65,1,1], prev=f"draft{slot}Prev")
        children = nodes[-1]["children"]
        children[-1]["properties"].update(rect(SLOT_NUMBER_WIDTH, 2, 196-SLOT_NUMBER_WIDTH, 18))
        children.append(text(ident+"-number", _s(key+".number"), rect(0, 2, SLOT_NUMBER_WIDTH, 17), 14))
    button("host-skill", "draft17Next", (435, 385, 196, 20), (435, 215, 175, 24), _s("create.draft.level"),
           enabled=_s("create.draft.skill"), prev="draft17Prev")
    button("host-quick", "quickBotsShow", (207, 215, 196, 24), (207, 215, 196, 24), _s("create.draft.quickOpen"))
    show("host-quick", _and(academy, _s("create.draft.quick")))

    media = []
    for name in ("shot", "movie"):
        ident = "host-"+name
        media.append(picture(ident, "", {**FULL, "pointer-events": keyword("none")}, fit="fill"))
        doc.bind(ident+".image", ident, "image", _sel(visible, _s("create."+name), ""))
    preview = group("host-preview", {**geometry("host-preview", (7, 57, 190, 141), (314, 254, 210, 158),
                     (290, 124, 320, 240)), "border-width": length(2), "border-color": colour([.265, .824, .886, .5])}, media)

    rows = []
    for i in range(-1, MAP_ROWS+1):
        ident = f"host-map{i+1}"
        event = f"hostPick{i+1}"
        chosen = {"op": "+", "args": [_s("create.map_first"), i]}
        selected = _eq(_s("create.map_selected"), chosen)
        available = {"op": "<", "args": [chosen, _s("create.map_count")]}
        title = _s(f"create.map{i}")
        if i < 0 or i == MAP_ROWS:
            action = "mapsNewer" if i < 0 else "mapsOlder"
            title = "#str_231127" if i < 0 else "#str_231128"
            if i < 0:
                available = {"op": ">", "args": [_s("create.map_first"), 0]}
            doc.events[event] = [{"op": "action", "action": action}]
        else:
            doc.events[event] = [{"op": "setState", "values": {"create.pick": i}}, {"op": "action", "action": "createMap"}]
        prompt = text(ident+"-name", title, rect(4, 1, 166, 16), 15, align="left")
        states = doc.states(ident, {mode: [(prompt["id"], "color", colour([1,.682,0,1] if hot else [1,1,1,1]))]
                              for mode, hot in (("default", False), ("hover", True), ("focus", True), ("pressed", True), ("disabled", False))})
        rows.append(group(ident, {"position": keyword("relative"), "height": length(24), "width": length(100, "%"),
                          "display": keyword("block"), "background-color": colour([.3,.3,.85,0])}, [prompt],
                          control={"role":"button", "event":event, "label":PLACEHOLDER, "states":states}))
        doc.bind(ident + ".show", ident, "display", _sel(available, "block", "none"))
        doc.bind(ident + ".pitch", ident, "height", _sel(solo, 30, 24))
        doc.bind(ident+".active", ident, "background-color", [.3,.3,.85,_sel(selected,.55,0)])
    maps = group("host-maps", {**geometry("host-maps", (6,205,192,211), (2,244,200,178), (35,125,194,250)),
                 "overflow": keyword("auto"), "display": keyword("block")}, rows)
    map_bar = classic_scrollbar(doc, "host-scroll", "host-maps", PLACEHOLDER, visible, academy,
                                geometry("host-scroll", (181,206,16,209), (185,245,16,176), (212,126,16,248)))
    map_bar["properties"]["display"] = keyword("block")
    doc.bind("host-scroll.show", "host-scroll", "display", _sel(_and(solo, rules), "none", "block"))
    doc.bind("host-maps.show", "host-maps", "display", _sel(_and(solo, rules), "none", "block"))
    doc.events["hostStart"] = [{"op":"action", "action":"createStart"}]
    for i, (name, event) in enumerate((("back","onBack"), ("advanced","advancedShow"), ("begin","hostStart"))):
        x = 10 + i*210
        button("host-"+name, event, (x,430,200,32), (x,444,200,32), caption(i+3),
               enabled=_s("create.draft.advanced") if i == 1 else has_selection if i == 2 else None)
    # createserver.menu displays the focused item's description in the
    # lower margin. Use the same focus channel as the two host popups.
    hints = {"host-"+tag: caption(index) for index, tag in enumerate(
             ("mode", "name", "back", "advanced", "begin"), 6)}
    for node in list(nodes):
        ident = node["id"]
        key = "create.draft." + ident.removeprefix("host-") + "Hint"
        hint = hints.get(ident) or (_s(key) if key in doc.state else None)
        if hint and "control" in node:
            detail = 100 + len(nodes)
            node["control"]["detail"] = detail
            hint_id = ident + "-hint"
            nodes.append(text(hint_id, hint, geometry(hint_id, (10,462,620,18), (10,423,620,20)),
                              15, (.45,.85,1,1)))
            show(hint_id, _eq(_s("quickBots.detail"), detail))
    host = group("host-settings", {**FULL, "display": keyword("block")}, nodes)
    doc.bind("host-settings.show", "host-settings", "display", _sel(solo, "none", "block"))

    # quickgame.menu and quickgame2.menu share the active map, thumbnail
    # and preview lease. Neither page exposes the public server settings.
    heading = [.549, .854, 1, 1]
    nodes = [
        image("solo-band", "", "menu_buttonback", rect(150, 11, 340, 30)),
        text("solo-title", solo_label(0), rect(50, 14, 540, 20), 19, heading),
        group("solo-mat", {**rect(280, 104, 340, 280), "background-color": colour([0, 0, .6, .5]),
                           "border-width": length(1.5), "border-color": colour([0, 0, .6, 1])}, []),
    ]
    button("solo-mode", "hostNext", (170,60,300,32), (170,60,300,32), caption(1), prev="hostPrev")
    _mode_choice(doc, nodes[-1])
    show("solo-mode", _not(rules))
    nodes.append(text("solo-listing", solo_label(1), rect(30,105,200,24), 17, heading))
    show("solo-listing", _not(rules))
    nodes.append(group("solo-map-fill", {**rect(35,125,194,250), "background-color": colour([0,0,.5,.75]),
                        "border-width": length(1.5), "border-color": colour([.79,.64,.22,.5])}, []))
    show("solo-map-fill", _not(rules))
    for i, y in enumerate((110, 200, 280), 4):
        ident = f"solo-heading{i}"
        nodes.append(text(ident, solo_label(i), rect(5,y,240,20), 17, heading))
        show(ident, rules)
    siege = _s("create.draft.siege")
    duel = _s("create.draft.duel")
    for name, y in (("saberonly", 130), ("disable", 150), ("mastery", 170)):
        key = "create.draft." + name
        bounds = (5, y, 240, 20)
        button("solo-"+name, "arena"+name.capitalize(), bounds, bounds, _s(key+"Label"), _s(key+"Value"),
               enabled=_s(key+"Available"), tint=[.615,.615,.956,1], prev="onRightClick::arena-"+name)
        show("solo-"+name, rules if name == "saberonly" else _and(rules, _not(siege)))
    # Solo keeps the time limit visible in Duel. The three scoring
    # fields share one position, selected by the current game type.
    for name, action, key, _, minimum, maximum, message in entries:
        bounds = (5, {"bots": 300, "maxplayers": 320, "timelimit": 220}.get(name, 240), 240, 20)
        title = _s("create.draft." + ("win" if name == "wins" else name) + "Label")
        field(name, bounds, bounds, title, action, "create.draft.wins" if name == "wins" else "create."+name,
              maximum, minimum, key, message, prefix="solo-")
        gate = {"fraglimit": _and(_not(_or(duel, siege)), among(FRAG_TYPES)),
                "capturelimit": _and(_not(_or(duel, siege)), among(CAPTURE_TYPES)), "wins": duel,
                "bots": _not(siege)}.get(name, True)
        show("solo-"+name, _and(rules, gate))
    button("solo-skill", "draft17Next", (5,340,240,20), (5,340,240,20), solo_label(7), _s("create.draft.level"),
           enabled=_s("create.draft.skill"), prev="draft17Prev", tint=[.615,.615,.956,1])
    show("solo-skill", _and(rules, _not(siege)))
    button("solo-bots-open", "quickBotsShow", (5,360,240,20), (5,360,240,20), _s("create.draft.quickOpen"))
    show("solo-bots-open", _and(rules, _and(_not(siege), _s("create.draft.quick"))))

    doc.session("createSoloExit", "createSoloExit")
    doc.events["soloExit"] = [{"op": "action", "action": "createSoloExit"}]
    doc.events["soloNext"] = [{"op": "if", "condition": _and(solo, has_selection), "then": [
        {"op": "if", "condition": rules, "then": [{"op": "action", "action": "createStart"}],
         "else": [{"op": "setState", "values": {"create.soloRules": True}},
                  {"op": "focus", "control": "solo-timelimit"}]}]}]
    for name, event, x, title in (("back", "onBack", 59, caption(3)), ("exit", "soloExit", 255, solo_label(3)),
                                  ("next", "soloNext", 455, solo_label(2))):
        bounds = (x, 444, 130, 24)
        button("solo-"+name, event, bounds, bounds, title, enabled=has_selection if name == "next" else None)
    quick = group("solo-settings", {**FULL, "display": keyword("none")}, nodes)
    doc.bind("solo-settings.show", "solo-settings", "display", _sel(solo, "block", "none"))
    panel = group("host-panel", menu_canvas(clip=False), [*shared, host, quick, preview, maps, map_bar])
    return group("host-screen", {**FULL, "display": keyword("none"), "background-color": colour([0, 0, 0, 1])},
                 _arena_layers(doc, panel, visible, academy))


def _classic_browser(doc: Document, visible: dict) -> dict:
    """Retail joinserver.menu coordinates in the 640 by 480 menu space."""
    academy = _s("join.info.academy")
    doc.session("joinDataRate", "joinDataRate")
    doc.state["join.browser.rate"] = {"type": "string", "initial": ""}
    for key in ("join.appearanceCount", "join.appearanceTime"):
        doc.state[key] = {"type": "number", "initial": 0}
    for i in range(38):
        doc.state[f"join.browser.label{i}"] = {"type": "string", "initial": ""}

    def caption(i):
        return _s(f"join.browser.label{i}")

    def rect(x, y, w, h):
        return absolute(left=x*1.5, top=y*1.5, width=w*1.5, height=h*1.5)

    def geometry(ident, outcast, jedi):
        for prop, jo, ja in zip(("left", "top", "width", "height"), outcast, jedi):
            if jo != ja:
                doc.bind(ident + "." + prop, ident, prop, _sel(academy, ja*1.5, jo*1.5))
        return rect(*outcast)

    def image(ident, jo, ja, props):
        node = picture(ident, "", {**props, "pointer-events": keyword("none")}, fit="fill")
        jo = "q4-decl/jk2/controls/" + jo if jo else ""
        ja = "q4-decl/jk3/controls/" + ja if ja else ""
        doc.bind(ident + ".image", ident, "image", _sel(visible, _sel(academy, ja, jo), ""))
        return node

    def text(ident, value, props, size=17, tint=(1, 1, 1, 1), align="center"):
        node = label(ident, PLACEHOLDER, {**props, **typeface("profont", size, size+5, list(tint)),
                     "display": keyword("block"), "text-align": keyword(align), "pointer-events": keyword("none"),
                     "white-space": keyword("nowrap"), "overflow": keyword("hidden"), "text-overflow": keyword("ellipsis")})
        doc.bind(ident + ".text", ident, "text", value)
        return node

    nodes = [
        image("arena-center", "", "main_centerblue", rect(156, 154, 320, 240)),
        image("arena-left", "", "menu_side_text", rect(0, 0, 160, 480)),
        image("arena-right", "", "menu_side_text_right", rect(480, 0, 160, 480)),
        image("arena-band", "menu_blendbox", "menu_blendbox", rect(50, 4, 540, 16)),
        text("arena-heading", caption(0), rect(50, 4, 540, 16), 19),
    ]
    for name, pos in (("filter", (240, 24, 384, 60)), ("actions", (5, 398, 630, 22))):
        ident = "arena-base-" + name
        nodes.append(group(ident, {**rect(*pos), "display": keyword("none"),
                     "background-color": colour([0, 0, .35, .9])}, []))
        doc.bind(ident + ".show", ident, "display", _sel(academy, "block", "none"))

    def button(ident, value, action, jo, ja, hint=None, *, event=False, suffix=None, enabled=None, sort=None):
        small = jo[3] <= 26
        split = 33 if ident == "arena-mode" else 53
        art = image(ident + "-art", "menu_blendbox3" if small else "menu_buttonback", "menu_buttonback",
                    {**FULL, "display": keyword("block"), "opacity": number(0)})
        if ident.startswith("arena-action") or ident in ("arena-back", "arena-join"):
            ready = _or(academy, _eq(_s("join.appearanceCount"), 3))
            doc.bind(ident + ".appearance", art["id"], "display", _sel(ready, "block", "none"))
        controls = [art]
        for game, tint in (("jo", [.65, .65, 1, 1]), ("ja", [1, .682, 0, 1])):
            lid = ident + "-" + game
            props = {**absolute(left=0, top=0, bottom=0), "width": length(split if suffix or ident == "arena-mode" else 100, "%"),
                     "top": length(3 if small else 6)}
            controls.append(text(lid, value, props, 15 if small else 18, tint))
            doc.bind(lid + ".show", lid, "display", _sel(academy if game == "ja" else _not(academy), "block", "none"))
        if suffix:
            controls.append(text(ident + "-value", suffix, {"position": keyword("absolute"), "left": length(split, "%"),
                                 "width": length(100 - split, "%"), "top": length(3), "bottom": length(0)}, 15))
        states = doc.states(ident, {
            state: [(art["id"], "opacity", number(1 if hot else 0))] + [
                (node["id"], "color", colour([1, 1, 1, 1]) if hot else node["properties"]["color"]) for node in controls[1:]]
            for state, hot in (("default", False), ("hover", True), ("focus", True), ("pressed", True), ("disabled", False))
        })
        control = {"role": "button", "label": PLACEHOLDER, "states": states, "event" if event else "action": action}
        if hint is not None:
            control["detail"] = JOIN_ROWS + 100 + hint
        props = {**geometry(ident, jo, ja), "opacity": number(1)}
        if enabled:
            doc.bind(ident + ".enabled", ident, "enabled", enabled)
            doc.bind(ident + ".dim", ident, "opacity", _sel(enabled, 1, .45))
        if sort is not None:
            props["background-color"] = colour([.25, .25, .8, 0])
            doc.bind(ident + ".sort", ident, "background-color", [.25, .25, .8, _sel(_eq(_s("join.sort"), sort), .6, .2)])
        nodes.append(group(ident, props, controls, control=control))

    button("arena-scan", caption(1), "joinNewList", (16, 25, 180, 30), (15, 26, 180, 26), 18)
    button("arena-refresh", _s("join.info.label1"), "joinRefresh", (16, 60, 180, 30), (15, 54, 180, 26), 2)
    source = _sel(_eq(_s("join.source"), 0), "#str_200033", _sel(_eq(_s("join.source"), 1), "#str_200034", KEY_FAVORITES))
    button("arena-source", source, "onTabNext", (250, 22, 200, 24), (250, 26, 180, 18), 19, event=True)
    button("arena-mod", _sel(_ne(_s("join.mod"), ""), _s("join.mod"), "#str_223005"), "joinModNext",
           (250, 47, 200, 24), (250, 44, 180, 18), 20)
    doc.state["join.arenaMode"] = {"type": "number", "initial": 0}
    doc.state["join.arenaAcademy"] = {"type": "boolean", "initial": False}
    # UI_NetSource_HandleKey and UI_NetFilter_HandleKey reverse on mouse 2.
    # Route through the same tab actions so the browser keeps its modal guards.
    doc.events["onRightClick::arena-source"] = [{"op": "call", "event": "onTabPrevious"}]
    doc.events["onRightClick::arena-mod"] = [{"op": "action", "action": "joinModPrevious"}]
    doc.events["onRightClick::arena-mode"] = [{"op": "action", "action": "joinGameTypePrevious"}]
    button("arena-mode", caption(2), "joinGameTypeNext", (250, 72, 200, 24), (250, 62, 180, 18), 21)
    _mode_choice(doc, nodes[-1], join=True)
    for i, key in enumerate(("Empty", "Full", "Rate")):
        # Q4 stores an exclusion mask. Both retail checkboxes mean include.
        suffix = _s("join.browser.rate") if i == 2 else _sel(_s("join.filter" + key), caption(17), caption(16))
        button("arena-" + key.lower(), caption(3+i), "joinDataRate" if i == 2 else "joinFilter" + key,
               (460, 22+i*25, 150, 24), (430, 26+i*18, 180, 18), 22+i, suffix=suffix)
    columns = (("name", 10, 265, 1), ("map", 275, 125, 4), ("players", 400, 60, 2),
               ("type", 460, 100, 3), ("ping", 560, 52, 0))
    for i, (key, x, width, sort) in enumerate(columns):
        action = ("joinSortName", "joinSortMap", "joinSortPlayers", "joinSortGameType", "joinSortPing")[i]
        button("arena-sort-" + key, caption(9+i), action, (x, 103, width, 26), (x, 88, width, 26), 25+i, sort=sort)

    rows = []
    for i in range(JOIN_ROWS):
        ident = f"server-{i}-classic"
        pos = {"op": "+", "args": [_s("join.first"), i]}
        chosen = _eq(_s("join.selected"), pos)
        event = f"arenaSelect{i}"
        doc.events[event] = [{"op": "if", "condition": chosen, "then": [{"op": "action", "action": "joinServer"}],
                              "else": [{"op": "setState", "values": {"join.pick": i}}, {"op": "action", "action": "joinPick"}]}]
        cells = [text(ident + "-" + key, _s(f"join.row{i}.{key}"), rect(x-9, 3, width-3, 18), 15,
                      align="left" if col < 2 else "center") for col, (key, x, width, _) in enumerate(columns)]
        line = group(ident + "-focus", {**FULL, "pointer-events": keyword("none"), "opacity": number(0),
                     "background-color": colour([.35, .5, 1, .32])}, [])
        states = doc.states(ident, {state: [(line["id"], "opacity", number(1 if hot else 0))]
                             for state, hot in (("default", False), ("hover", True), ("focus", True),
                                                ("pressed", True), ("disabled", False))})
        rows.append(group(ident, {"position": keyword("relative"), "display": keyword("none"), "height": length(30),
                     "box-sizing": keyword("border-box"), "border-width": length(.5), "border-color": colour([.2, .2, .5, .5]),
                     "background-color": colour([0, 1, 0, 0])}, [line, *cells],
                     control={"role": "button", "label": "#str_200036", "states": states, "event": event}))
        doc.bind(ident + ".display", ident, "display", _sel({"op": "<", "args": [pos, _s("join.count")]}, "block", "none"))
        doc.bind(ident + ".pitch", ident, "height", _sel(academy, 39, 30))
        doc.bind(ident + ".mark", ident, "background-color", [_sel(academy, 1, 0), 1, _sel(academy, 1, 0), _sel(chosen, .25, 0)])
    nodes.append(group("arena-servers", {**geometry("arena-servers", (10, 128, 604, 225), (10, 112, 604, 264)),
                 "overflow": keyword("auto"), "background-color": colour([.25, .25, .8, .25])}, rows))
    nodes.append(classic_scrollbar(doc, "arena-scroll", "arena-servers", "#str_200187", visible, academy,
                                  geometry("arena-scroll", (614, 129, 16, 223), (614, 113, 16, 262)), 30))
    nodes.append(text("arena-status", _sel(_ne(_s("join.notice"), ""), _s("join.notice"), _s("join.status")),
                      geometry("arena-status", (10, 360, 285, 25), (10, 376, 213, 20)), 15, align="left"))
    button("arena-prev", "#str_231131", "serversNewer", (300, 360, 90, 22), (223, 376, 148, 20),
           enabled={"op": ">", "args": [_s("join.first"), 0]})
    button("arena-next", "#str_231132", "serversOlder", (395, 360, 90, 22), (371, 376, 148, 20),
           enabled={"op": "<", "args": [{"op": "+", "args": [_s("join.first"), JOIN_ROWS]}, _s("join.count")]})
    button("arena-view", "#str_234133", "arenaExtended", (510, 360, 120, 22), (519, 376, 111, 20), event=True)
    for i, (slot, action, hint) in enumerate(((5, "joinPasswordOpen", 30), (10, "joinNewFavorite", 31),
                                              (14, "joinFavorite", 32), (16, "joinInfo", 34), (17, "joinLookupOpen", 35))):
        value = _s(f"join.info.label{slot}")
        if slot == 14:
            value = _sel(_s("join.favorite"), _s("join.info.label15"), value)
        button(f"arena-action{i}", value, action, (10+i*125, 390, 120, 32), (10+i*125, 402, 120, 20),
               hint, enabled=_s("join.info.available") if slot in (5, 14, 16) else None)
    button("arena-back", caption(14), "back", (10, 430, 200, 32), (59, 444, 130, 24), 36)
    doc.session("joinExit", "joinExit")
    doc.state["join.exit"] = {"type": "string", "initial": ""}
    button("arena-exit", _s("join.exit"), "joinExit", (255,444,130,24), (255,444,130,24))
    nodes[-1]["properties"]["display"] = keyword("none")
    doc.bind("arena-exit.show", "arena-exit", "display", _sel(_and(academy, _ne(_s("join.exit"), "")), "block", "none"))
    button("arena-join", caption(15), "joinServer", (430, 430, 200, 32), (455, 444, 175, 32), 37,
           enabled=_ne(_s("join.selected"), -1))
    for slot in (2, *range(18, 38)):
        if slot == 33:
            continue
        ident = f"arena-help{slot}"
        value = _s("join.info.label2") if slot == 2 else caption(slot)
        if slot == 32:
            value = _sel(_s("join.favorite"), caption(33), value)
        nodes.append(text(ident, value, geometry(ident, (15, 462, 610, 18), (15, 423, 610, 18)), 15, [.45, .85, 1, 1]))
        doc.bind(ident + ".show", ident, "display", _sel(_eq(_s("join.detail"), JOIN_ROWS + 100 + slot), "block", "none"))
    panel = group("arena-browser", menu_canvas(clip=False), nodes)
    return group("arena-screen", {**FULL, "display": keyword("none"), "background-color": colour([0, 0, 0, 1])},
                 _arena_layers(doc, panel, visible, academy))


def _server_dialogs(doc: Document) -> tuple[dict, dict, dict, dict]:
    """Both serverinfo_popmenu layouts use a 360-unit frame and a 16-unit row pitch."""
    academy = _s("join.info.academy")
    # The browser already publishes row focus through join.detail. Keep
    # dialog help subjects outside the selectable server range.
    for i in range(24):
        doc.state[f"join.info.label{i}"] = {"type": "string", "initial": ""}
    for action in ("joinInfoDone", "joinInfoEscape"):
        doc.session(action, action)
    doc.events["joinInfoBack"] = [{"op": "action", "action": "joinInfoEscape"}]
    doc.events["joinInfoHide"] = [{"op": "setState", "values": {"join.info.open": False}}]
    doc.events["joinInfoShow"] = [{"op": "setState", "values": {"join.info.open": True}}]

    def artwork(ident, name, props, *, outcast=False):
        node = picture(ident, "", {**props, "pointer-events": keyword("none")}, fit="fill")
        image = _sel(academy, "" if outcast else "q4-decl/jk3/controls/" + name, "q4-decl/jk2/controls/" + name)
        opened = "join.lookup.open" if ident.startswith("lookup-") else "join.newFavorite.open" if ident.startswith("favorite-") else (
            "join.password.open" if ident.startswith("password-") else "join.info.open")
        doc.bind(ident + ".image", ident, "image", _sel(_s(opened), image, ""))
        return node

    def button(ident, key, props, close=False, entry=False, lookup=None):
        # Academy moves the shared button_glow across the frame. The wider
        # highlight never changes the two adjacent 170-unit input rectangles.
        bg = artwork(ident + "-bg", "menu_buttonback", {
            **absolute(left=0, top=0, width=255, height=45), "opacity": number(0)})
        glow = (("left", 0, -15), ("width", 300, 360), ("top", 0, 4.5), ("height", 45, 39)) if entry else (
            ("left", 0, -15), ("width", 255, 300), ("height", 45, 42))
        if lookup:
            # setitemrect on Search differs from Done and Join.
            lead, span = (0, 225) if ident == "lookup-search" else (-30, 240)
            glow = (("left", 0, lead), ("width", 180, span), ("top", 0, 3), ("height", 45, 39))
        for prop, jo, ja in glow:
            doc.bind(ident + ".glow." + prop, bg["id"], prop, _sel(academy, ja, jo))
        labels = []
        for game, tint in (("jk2", [.65, .65, 1, 1]), ("jk3", [1, .682, 0, 1])):
            lid = ident + "-" + game
            labels.append(label(lid, key, {**FULL, "display": keyword("block"), **typeface("profont", 18, 45, tint),
                                           "text-align": keyword("center"), "pointer-events": keyword("none")}))
            doc.bind(lid + ".text", lid, "text", _s(f"join.info.label{lookup}" if lookup else "join.info.label8" if entry else "join.info.label3" if close else "join.info.label1"))
            doc.bind(lid + ".display", lid, "display", _sel(academy if game == "jk3" else _not(academy), "block", "none"))
        states = doc.states(ident, {
            state: [(bg["id"], "opacity", number(1 if hot else 0))] + [
                (node["id"], "color", colour([1, 1, 1, 1]) if hot else node["properties"]["color"]) for node in labels]
            for state, hot in (("default", False), ("hover", True), ("focus", True), ("pressed", True), ("disabled", False))
        })
        return group(ident, props, [bg, *labels], control={"role": "button", "label": key, "states": states,
                     "detail": JOIN_ROWS + (9 if entry else 4 if close else 2), "action": "joinPasswordDone" if entry else "joinInfoDone" if close else "joinInfo"})

    def hint(slot):
        ident = f"info-desc{slot}"
        node = label(ident, PLACEHOLDER, {
            **absolute(left=0, top=495, width=360 if 4 < slot < 19 or slot == 39 else 540, height=30),
            **typeface("profont", 15, 30, [.235, .882, .847, 1]),
            "text-align": keyword("center"), "display": keyword("none"),
            "pointer-events": keyword("none"), "overflow": keyword("hidden")})
        doc.bind(ident + ".text", ident, "text", _s(f"join.info.label{9 if slot == 39 else 4 if slot == 24 else slot}"))
        doc.bind(ident + ".show", ident, "display", _sel(_eq(_s("join.detail"), JOIN_ROWS + slot), "block", "none"))
        doc.bind(ident + ".color", ident, "color",
                 [_sel(academy, 1, .235), _sel(academy, .682, .882), _sel(academy, 0, .847), _sel(academy, .8, 1)])
        doc.bind(ident + ".top", ident, "top", _sel(academy, 510, 507) if 19 <= slot <= 24 else _sel(academy, 246 if slot > 9 else 243, 225) if slot > 4 else _sel(academy, 495, 492))
        return node

    frame = artwork("info-frame", "menu_box_ingame", FULL, outcast=True)
    blue = group("info-blue", {**FULL, "display": keyword("none"), "box-sizing": keyword("border-box"), "border-width": length(1.5),
                                "border-color": colour([0, 0, .8, 1]), "background-color": colour([0, 0, .35, .9])})
    doc.bind("info-blue.display", "info-blue", "display", _sel(academy, "block", "none"))
    band = absolute(left=15, top=7.5, width=510, height=30)
    heading = label("info-title", "#str_200260", {**band, **typeface("profont", 19, 30, [1, 1, 1, 1]),
                                                  "text-align": keyword("center")})
    doc.bind("info-title.text", "info-title", "text", _s("join.info.label0"))
    doc.bind("info-title.color", "info-title", "color", [_sel(academy, .549, 1), _sel(academy, .854, 1), 1, 1])
    rows = []

    def row(ident, items, when=None):
        cells = []
        for col, value in items:
            cid = f"{ident}-{col}"
            x = [2, 40, 90, 135, 320]
            # findplayer retains Outcast columns in both titles.
            xa = x if ident.startswith("lookup-") else [2, 50, 100, 150, 320]
            end = 4 if len(items) == 1 else 3 if col == 0 and len(items) == 2 else col + 1
            cell = label(cid, value if isinstance(value, str) else PLACEHOLDER, {
                **absolute(left=x[col]*1.5, top=0, width=(x[end]-x[col])*1.5, height=24),
                **typeface("profont", 15, 24, [1, 1, 1, 1]), "overflow": keyword("hidden"),
                "white-space": keyword("nowrap"), "text-overflow": keyword("ellipsis")})
            for prop, jo, ja in (("left", x[col], xa[col]), ("width", x[end]-x[col], xa[end]-xa[col])):
                if jo != ja:
                    doc.bind(cid + "." + prop, cid, prop, _sel(academy, ja*1.5, jo*1.5))
            if not isinstance(value, str):
                doc.bind(cid + ".text", cid, "text", value)
            cells.append(cell)
        line = group(ident, {"position": keyword("relative"), "display": keyword("block"), "height": length(24)}, cells)
        if when:
            doc.bind(ident + ".display", ident, "display", _sel(when, "block", "none"))
        rows.append(line)

    for name, key in (("name", "#str_200036"), ("address", "#str_231030"), ("type", "#str_42014"), ("map", "#str_200040")):
        row("info-" + name, [(0, key), (3, _s("join.detail." + name))])
    # The inspector already publishes the map as its first setting.
    for i in range(1, DETAIL_SETTINGS):
        field = _s(f"join.detail.setting{i}")
        row(f"info-rule{i}", [(0, field)], _ne(field, ""))
    count = _s("join.detail.playerCount")
    row("info-columns", [(1, "#str_200198"), (2, "#str_200037"), (3, "#str_200242")], _ne(count, 0))
    for i in range(32):
        doc.state[f"join.info.number{i}"] = {"type": "string", "initial": ""}
        values = [(0, _s(f"join.info.number{i}"))]
        for col, key in enumerate(("score", "ping", "name"), 1):
            name = f"join.info.{key}{i}"
            doc.state[name] = {"type": "string", "initial": ""}
            values.append((col, _s(name)))
        row(f"info-player{i}", values, {"op": ">", "args": [count, i]})
    box = group("info-list", {**absolute(left=15, top=40.5, width=510, height=420),
                "box-sizing": keyword("border-box"), "border-width": length(1.5), "border-color": colour([.5, .5, .5, 1]),
                "background-color": colour([0, 0, 0, .5]), "overflow": keyword("auto")}, rows)
    info_scroll = classic_scrollbar(doc, "info-scroll", "info-list", "#str_200036", _s("join.info.open"),
                                    academy, absolute(499.5, 42, 24, 417))
    panel = group("info-panel", {**absolute(top=90, width=540, height=540), "left": length(50, "%"),
                  "margin-left": length(-270)}, [frame, blue, artwork("info-band", "menu_blendbox", band), heading, box, info_scroll,
                  button("info-refresh", "#str_200028", absolute(left=15, top=465, width=255, height=45)),
                  button("info-done", "#str_232772", absolute(left=270, top=465, width=255, height=45), True),
                  hint(2), hint(4)])
    modal = group("join-info", {**FULL, "display": keyword("none")}, [panel],
                  modal={"initialFocus": "info-done", "back": "joinInfoBack"})
    doc.bind("join-info.display", "join-info", "display", _sel(_s("join.info.open"), "block", "none"))
    password = "join.password"
    doc.state[password] = {"type": "string", "initial": ""}
    doc.state["join.password.open"] = {"type": "boolean", "initial": False}
    for verb in ("joinPasswordDone", "joinPasswordCancel"):
        doc.session(verb, verb)
    for name, verb in (("Back", "Cancel"), ("Entered", "Done")):
        doc.events["joinPassword" + name] = [{"op": "action", "action": "joinPassword" + verb}]
    for name, values in (("Show", {"join.password.open": True}), ("Hide", {"join.password.open": False}),
                         ("Clear", {"join.password.open": False, password: ""})):
        doc.events["joinPassword" + name] = [{"op": "setState", "values": values}]

    def entry_dialog(favorite):
        prefix = "favorite" if favorite else "password"
        shown = _s("join.newFavorite.open" if favorite else "join.password.open")
        field_id = prefix + "-entry"
        field_states = doc.states(field_id, {
            state: [(field_id, "background-color", colour([.25, .25, .25, .75 if hot else .5]))]
            for state, hot in (("default", False), ("hover", True), ("focus", True), ("pressed", True), ("disabled", False))
        })
        x, y, w, h = (15, 88.5, 330, 30) if favorite else (30, 75, 300, 45)
        key = "#str_200025" if favorite else "#str_233850"
        # OpenJK extends the original 21-character favorite field to fit IPv6.
        field = text_row(doc, field_id, key, w, 24, "join.newFavorite.address" if favorite else password,
                         "joinFavoriteEntered" if favorite else "joinPasswordEntered", 48 if favorite else 15, h,
                         allow_empty=True, masked=not favorite, caption=False, feedback=field_states)
        field["control"]["detail"] = JOIN_ROWS + (13 if favorite else 7)
        field["properties"].update({**absolute(left=x, top=y, width=w, height=h),
                                    "background-color": colour([.25, .25, .25, .5])})
        # Keep the retained editor's caret, mask and IME. Both games draw a flat entry box.
        parts = field["control"]["parts"]
        field["children"] = [node for node in field["children"] if node["id"] in (parts["viewport"], parts["validation"])]
        viewport = next(node for node in field["children"] if node["id"] == parts["viewport"])
        viewport["children"] = [node for node in viewport["children"] if node["id"] != field_id + "-field"]
        border = group(prefix + "-border", {"display": keyword("none"), **absolute(left=x, top=y, width=w, height=h),
                       "pointer-events": keyword("none"), "box-sizing": keyword("border-box"),
                       "border-width": length(1.5), "border-color": colour([.79, .64, .22, 1])})
        doc.bind(prefix + "-border.visible", border["id"], "display", _sel(academy, "block", "none"))
        band = absolute(left=15, top=7.5, width=330, height=30)
        title_color = [_sel(academy, .549, 1), _sel(academy, .854, 1), 1, 1]
        heading = label(prefix + "-title", key, {**band, **typeface("profont", 19, 30, [1, 1, 1, 1]),
                                                 "text-align": keyword("center")})
        doc.bind(prefix + "-title.text", heading["id"], "text", _s("join.info.label11" if favorite else "join.info.label6"))
        doc.bind(prefix + "-title.color", heading["id"], "color", title_color)
        background = group(prefix + "-blue", dict(blue["properties"]))
        doc.bind(prefix + "-blue.display", background["id"], "display", _sel(academy, "block", "none"))
        strip = artwork(prefix + "-band", "menu_blendbox", band, outcast=favorite)
        extras = []
        if favorite:
            glow = picture("favorite-title-glow", "", absolute(left=0, top=6, width=405, height=33), fit="fill")
            doc.bind("favorite.glow", glow["id"], "image", _sel(_and(academy, shown), "q4-decl/jk3/controls/menu_buttonback", ""))
            doc.bind("favorite.title.x", heading["id"], "left", _sel(academy, 7.5, 15))
            caption = label("favorite-caption", key, {**absolute(left=15, top=52.5, width=330, height=30),
                            **typeface("profont", 18, 30, [1, 1, 1, 1]), "text-align": keyword("center")})
            doc.bind("favorite.caption", caption["id"], "text", _s("join.info.label12"))
            doc.bind("favorite.color", caption["id"], "color", title_color)
            error = label("favorite-error", PLACEHOLDER, {**absolute(left=15, top=121, width=330, height=42),
                          **typeface("profont", 14, 20, [1, .7, .35, 1]), "text-align": keyword("center")})
            doc.bind("favorite.error", error["id"], "text", _s("join.newFavorite.error"))
            extras = [glow, caption, error]
        done = button(prefix + "-done", "#str_42926", absolute(left=30, top=165, width=300, height=45), True, True)
        if favorite:
            done["control"].update(action="joinSaveFavorite", detail=JOIN_ROWS + 39)
        box = group(prefix + "-panel", {**absolute(top=225, width=360, height=270), "left": length(50, "%"),
                    "margin-left": length(-180)}, [
            artwork(prefix + "-frame", "menu_box_ingame", FULL, outcast=True), background, strip, *extras,
            heading, field, border, done, hint(13 if favorite else 7), hint(39 if favorite else 9)])
        prompt = group("join-" + prefix, {**FULL, "display": keyword("none")}, [box],
                       modal={"initialFocus": field_id, "back": "joinFavoriteBack" if favorite else "joinPasswordBack"})
        doc.bind("join-" + prefix + ".display", prompt["id"], "display", _sel(shown, "block", "none"))
        return prompt

    for verb in ("joinNewFavorite", "joinSaveFavorite", "joinCancelFavorite", "joinPasswordOpen", "joinInfo"):
        doc.session(verb, verb)
    for name in ("address", "error"):
        doc.state["join.newFavorite." + name] = {"type": "string", "initial": ""}
    doc.state["join.newFavorite.open"] = {"type": "boolean", "initial": False}
    doc.events["joinFavoriteEntered"] = [{"op": "action", "action": "joinSaveFavorite"}]
    doc.events["joinFavoriteBack"] = [{"op": "action", "action": "joinCancelFavorite"}]
    for event, active in (("joinFavoriteShow", True), ("joinFavoriteDismiss", False)):
        doc.events[event] = [{"op": "setState", "values": {"join.newFavorite.open": active,
                              "join.newFavorite.error": "", "join.newFavorite.address": ""}}]
        # findplayer_popmenu uses its own feeder, separate from the live browser filter.
    for suffix in ("Open", "Search", "Done", "Join", "Pick", "Escape"):
        doc.session("joinLookup" + suffix, "joinLookup" + suffix)
    doc.state["join.lookup.open"] = {"type": "boolean", "initial": False}
    for key in ("query", "term", "map", "address", "summary"):
        doc.state["join.lookup." + key] = {"type": "string", "initial": ""}
    for key in ("count", "selected", "players", "pick"):
        doc.state["join.lookup." + key] = {"type": "number", "initial": -1 if key in ("selected", "pick") else 0}
    for event, value in (("Show", True), ("Hide", False)):
        doc.events["joinLookup" + event] = [{"op": "setState", "values": {"join.lookup.open": value}}]
    for event, action in (("Back", "Escape"), ("Entered", "Search")):
        doc.events["joinLookup" + event] = [{"op": "action", "action": "joinLookup" + action}]

    field = text_row(doc, "lookup-entry", "#str_200242", 375, 24, "join.lookup.query", "joinLookupEntered",
                     15, 37.5, allow_empty=True, caption=False, feedback=doc.states("lookup-entry", {
                         state: [("lookup-entry", "background-color", colour([.25, .25, .25, alpha]))]
                         for state, alpha in (("default", .5), ("hover", .75), ("focus", .75), ("pressed", .75), ("disabled", .5))}))
    field["control"]["detail"] = JOIN_ROWS + 19
    field["properties"].update({**absolute(left=150, top=45, width=375, height=37.5),
                                "background-color": colour([.25, .25, .25, .5]), "border-width": length(1.5),
                                "box-sizing": keyword("border-box"), "border-color": colour([.79, .64, .22, 1])})
    doc.bind("lookup-entry.border", "lookup-entry", "border-width", _sel(academy, 1.5, 0))
    parts = field["control"]["parts"]
    field["children"] = [node for node in field["children"] if node["id"] in (parts["viewport"], parts["validation"])]
    viewport = next(node for node in field["children"] if node["id"] == parts["viewport"])
    viewport["children"] = [node for node in viewport["children"] if node["id"] != "lookup-entry-field"]
    children = [artwork("lookup-frame", "menu_box_ingame", FULL, outcast=True),
                group("lookup-blue", {**blue["properties"], **absolute(left=-22.5, top=0, width=585, height=570)}, []),
                artwork("lookup-band", "menu_blendbox", band), field]
    doc.bind("lookup-blue.display", "lookup-blue", "display", _sel(academy, "block", "none"))
    for ident, slot, top, width in (("lookup-title", 17, 7.5, 510), ("lookup-caption", 18, 45, 135)):
        children.append(label(ident, PLACEHOLDER, {**absolute(left=15, top=top, width=width, height=30),
                        **typeface("profont", 18, 30, [1, 1, 1, 1]), "text-align": keyword("center")}))
        doc.bind(ident + ".text", ident, "text", _s(f"join.info.label{slot}"))
        doc.bind(ident + ".tint", ident, "color", [_sel(academy, .549, 1), _sel(academy, .854, 1), 1, 1])
    selected = _s("join.lookup.selected")
    valid = _ne(selected, -1)
    results = []
    for i in range(14):
        ident = f"lookup-result{i}"
        for key in ("addr", "name"):
            doc.state[f"join.lookup.{key}{i}"] = {"type": "string", "initial": ""}
        event = f"lookupChoose{i}"
        doc.events[event] = [{"op": "setState", "values": {"join.lookup.pick": i}},
                             {"op": "action", "action": "joinLookupPick"}]
        text = label(ident + "-text", PLACEHOLDER, {**FULL, **typeface("profont", 15, 24, [1, 1, 1, 1]),
                     "pointer-events": keyword("none"), "overflow": keyword("hidden")})
        doc.bind(ident + ".text", text["id"], "text", _s(f"join.lookup.name{i}"))
        states = doc.states(ident, {state: [(text["id"], "color", colour(tint))]
                           for state, tint in (("default", [1, 1, 1, 1]), ("hover", [1, .8, 0, 1]),
                                               ("focus", [1, .8, 0, 1]), ("pressed", [1, 1, 1, 1]), ("disabled", [.5]*4))})
        results.append(group(ident, {"position": keyword("relative"), "display": keyword("none"), "height": length(24),
                             "background-color": colour([0, .35, .7, 0])}, [text],
                             control={"role": "button", "label": KEY_SEARCH_HINT, "states": states, "event": event}))
        doc.bind(ident + ".display", ident, "display", _sel({"op": ">", "args": [_s("join.lookup.count"), i]}, "block", "none"))
        doc.bind(ident + ".mark", ident, "background-color", [0, .35, .7, _sel(_eq(selected, i), .7, 0)])
    # Outcast puts the result summary in the feeder. Academy reserves a
    # separate strip below the focus help, even when there are no matches.
    summary = label("lookup-total", PLACEHOLDER, {
        "position": keyword("relative"), "display": keyword("block"), "height": length(24),
        **typeface("profont", 15, 24, [.55, .85, 1, 1]), "text-align": keyword("center")})
    total = _s("join.lookup.summary")
    doc.bind("lookup-total.text", "lookup-total", "text", total)
    doc.bind("lookup-total.show", "lookup-total", "display",
             _sel(_and(_not(academy), _ne(total, "")), "block", "none"))
    results.append(summary)
    # Academy reserves serversFoundMsg below the list rather than adding
    # a selectable row. Its 390-unit blue frame starts 15 units left of the grid.
    strip = {**absolute(left=-15, top=540, width=585, height=45), "display": keyword("none")}
    children.extend([
        artwork("lookup-summary-band", "menu_blendbox", strip),
        label("lookup-summary", PLACEHOLDER, {**strip, **typeface("profont", 16, 30, [.549, .854, 1, 1]),
              "text-align": keyword("left"), "overflow": keyword("hidden"), "pointer-events": keyword("none")})])
    doc.bind("lookup-summary.text", "lookup-summary", "text", total)
    for ident in ("lookup-summary-band", "lookup-summary"):
        doc.bind(ident + ".show", ident, "display", _sel(_and(academy, _ne(total, "")), "block", "none"))
    rows = []
    for key, title in (("address", "#str_231030"), ("map", "#str_200040")):
        row("lookup-" + key, [(0, title), (3, _s("join.lookup." + key))], valid)
    row("lookup-heading", [(1, "#str_200198"), (2, "#str_200037"), (3, "#str_200242")], valid)
    for i in range(32):
        values = []
        for col, key in enumerate(("score", "ping", "player"), 1):
            name = f"join.lookup.{key}{i}"
            doc.state[name] = {"type": "string", "initial": ""}
            values.append((col, _s(name)))
        row(f"lookup-roster{i}", values, _and(valid, {"op": ">", "args": [_s("join.lookup.players"), i]}))
    for ident, entries, y, height in (("lookup-list", results, 90, 135), ("lookup-details", rows, 240, 225)):
        props = {**box["properties"], **absolute(left=15, top=y, width=510, height=height)}
        if ident == "lookup-details":
            props["background-color"] = colour([0, 0, 0, 1])
        children.append(group(ident, props, entries))
        children.append(classic_scrollbar(doc, ident + "-scroll", ident, KEY_SEARCH_HINT, _s("join.lookup.open"),
                                          academy, absolute(499.5, y + 1.5, 24, height - 3)))
    for i, (action, slot, help_slot) in enumerate((("Search", 20, 21), ("Done", 3, 24), ("Join", 22, 23))):
        ident = "lookup-" + action.lower()
        node = button(ident, KEY_SEARCH_HINT, absolute(left=i*180, top=465, width=180, height=45), lookup=slot)
        node["control"].update(action="joinLookup" + action, detail=JOIN_ROWS + help_slot)
        children.append(node)
    doc.bind("lookup-join.enabled", "lookup-join", "enabled", valid)
    for slot in (19, 21, 23, 24):
        children.append(hint(slot))
    lookup = group("join-lookup", {**FULL, "display": keyword("none")},
                   [group("lookup-panel", {**absolute(top=90, width=540, height=540),
                          "left": length(50, "%"), "margin-left": length(-270)}, children)],
                   modal={"initialFocus": "lookup-entry", "back": "joinLookupBack"})
    doc.bind("join-lookup.display", "join-lookup", "display", _sel(_s("join.lookup.open"), "block", "none"))
    return modal, entry_dialog(False), entry_dialog(True), lookup


def _classic_join_actions(doc: Document) -> dict:
    academy = _s("join.info.academy")
    classic = _s("join.classic")
    children = []
    for ident, key, slot, verb in (
        ("server-password", "#str_233850", 5, "joinPasswordOpen"),
        ("server-create", KEY_FAVORITES, 10, "joinNewFavorite"),
        ("server-star", FAVORITE_KEYS[0], 14, "joinFavorite"),
        ("server-info", "#str_200190", 16, "joinInfo"),
        ("server-find", KEY_SEARCH_HINT, 17, "joinLookupOpen"),
    ):
        glow = picture(ident + "-glow", "", {**FULL, "opacity": number(0), "pointer-events": keyword("none")}, fit="fill")
        doc.bind(ident + ".art", glow["id"], "image", _sel(classic, _sel(academy,
                 "q4-decl/jk3/controls/menu_buttonback", "q4-decl/jk2/controls/menu_buttonback"), ""))
        labels = []
        for game, tint in (("jk2", [.65, .65, 1, 1]), ("jk3", [1, .682, 0, 1])):
            lid = ident + "-" + game
            labels.append(label(lid, key, {**FULL, **typeface("profont", 16, 36, tint),
                           "display": keyword("block"), "text-align": keyword("center"),
                           "pointer-events": keyword("none"), "overflow": keyword("hidden")}))
            value = _s(f"join.info.label{slot}")
            if slot == 14:
                value = _sel(_s("join.favorite"), _s("join.info.label15"), value)
            doc.bind(lid + ".text", lid, "text", value)
            doc.bind(lid + ".visible", lid, "display", _sel(academy if game == "jk3" else _not(academy), "block", "none"))
        states = doc.states(ident, {
            state: [(glow["id"], "opacity", number(1 if hot else 0))] + [
                (node["id"], "color", colour([1, 1, 1, 1]) if hot else node["properties"]["color"]) for node in labels]
            for state, hot in (("default", False), ("hover", True), ("focus", True), ("pressed", True), ("disabled", False))
        })
        control = {"role": "button", "label": key, "states": states, "action": verb}
        children.append(group(ident, {"position": keyword("relative"), "width": length(19, "%"),
                        "height": length(36), "opacity": number(1)}, [glow, *labels], control=control))
        if slot in (5, 14, 16):
            doc.bind(ident + ".enabled", ident, "enabled", _s("join.info.available"))
            doc.bind(ident + ".opacity", ident, "opacity", _sel(_s("join.info.available"), 1, .35))
    bar = group("join-classic-strip", {"position": keyword("relative"), "display": keyword("none"),
                "flex-direction": keyword("row"), "justify-content": keyword("space-around"),
                "height": length(36), "flex-shrink": number(0), "background-color": colour([0, 0, .35, .9])}, children)
    doc.bind("classic-strip.show", bar["id"], "display", _sel(classic, "flex", "none"))
    doc.bind("classic-strip.tint", bar["id"], "background-color", [0, 0, _sel(academy, .35, 0), _sel(academy, .9, .5)])
    return bar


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
    pieces.append(classic_highlight(name + "-strip", band))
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
        glow = button + "-glow"
        pieces.append(classic_highlight(glow, absolute(-15, 3 * U, 360, 39) if academy else FULL))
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
    doc.state["connect.requests"] = {"type": "number", "initial": 0}
    doc.session("connectAbort", "connectAbort")
    doc.events["onBack"] = [{"op": "action", "action": "connectAbort"}]
    frame = picture("connect-frame", "", {**FULL, "pointer-events": keyword("none")}, fit="cover")
    layers = []
    doc.bind("connect.frame", "connect-frame", "image", _sel(_eq(_s("jk.bindTitle"), 3),
             "q4-decl/jk3/controls/unknownmap_mp", "q4-decl/jk2/controls/unknownmap"))
    # Q4 has no global master MOTD in this handshake. Do not substitute
    # a cached server's greeting. Keep the PC layout in the 640 by 480 frame.
    for slot, y in (("map", 130), ("endpoint", 178), ("phase", 210), ("status", 306)):
        key = "connect." + slot if slot != "status" else slot
        doc.state[key] = {"type": "string", "initial": ""}
        for shadow in ([True, False] if slot == "endpoint" else [False]):
            name = "connect-" + slot + ("-shadow" if shadow else "")
            offset = 2 * U if shadow else 0
            ink = [0, 0, 0, 1] if shadow else [1, 1, 1, 1]
            layers.append(label(name, PLACEHOLDER, {
                "display": keyword("block"), **absolute(12 + offset, y * U + offset, CANVAS_W - 24, 156 if slot == "status" else 44),
                **typeface("profont", 24, 33, ink), "text-align": keyword("center"),
                "white-space": keyword("pre-wrap"), "overflow": keyword("hidden")}))
            doc.bind(name + ".text", name, "text", _s(key))
    doc.state["connect.transfer"] = {"type": "boolean", "initial": False}
    doc.state["transfer.cancelled"] = {"type": "boolean", "initial": False}
    doc.state["transfer.stage"] = {"type": "number", "initial": -1}
    # UI_DisplayDownloadInfo offsets are relative to the PC yStart of 130.
    # Only Academy shades the already painted connection artwork.
    shade = group("transfer-shade", {**FULL, "display": keyword("none"), "background-color": colour([0, 0, 0, .5])}, [])
    transfer = []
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
    # Both MP CG_LoadBar layouts share the same strip at y=448. The JKX
    # transfer extension only shows it when a byte count is available.
    stage = _s("transfer.stage")
    bar = loading_bar(doc, "transfer-progress", stage, "jk2mp")
    bar["properties"]["display"] = keyword("none")
    doc.bind("transfer.progress", "transfer-progress", "display", _sel(_eq(stage, -1), "none", "block"))
    transfer.append(bar)
    layers.append(group("transfer", {**FULL, "display": keyword("none")}, transfer))
    active = _and(_s("connect.transfer"), _not(_s("transfer.cancelled")))
    doc.bind("transfer.open", "transfer", "display", _sel(active, "block", "none"))
    doc.bind("transfer.shade", "transfer-shade", "display",
             _sel(_and(active, _eq(_s("jk.bindTitle"), 3)), "block", "none"))
    doc.bind("transfer.status", "connect-status", "display", _sel(active, "none", "block"))
    light = classic_highlight("connect-cancel-light", {**FULL, "opacity": number(0)})
    tint = [.63, .85, 1, 1]
    caption = label("connect-cancel-label", "#str_104340", {
        **FULL, **typeface("profont", 24, 38, tint), "pointer-events": keyword("none"),
        "text-align": keyword("center")})
    layers.append(group("connect-cancel", absolute(350, 628, 260, 39), [light, caption], control={
        "role": "button", "action": "connectAbort", "label": "#str_104340",
        "states": focus_states(doc, "connect-cancel", caption, tint, light=light["id"])}))
    page = group("connect-page", menu_canvas(), layers)
    return fit_narrow(doc.build(group("screen", {**FULL, "background-color": colour([0, 0, 0, 1]),
                       "font-family": font("marine"), "font-size": length(16), "color": colour([1]*4)}, [frame, shade, page])))


def _hero(doc, nodes, bindings, vr_cond):
    portrait = {"op": "<", "args": [_s(ASPECT_STATE), 1.0]}
    arena = {"state": "create.draft"}
    academy = {"state": "create.draft.academy"}

    def arena_value(active, other):
        return {"op": "select", "args": [arena, active, other]}

    bindings["create-shot.image"]["value"] = arena_value("", _s("create.shot"))

    with _before(doc, "create-hero-preset-label.text"):
        movie = picture("create-movie", "", {**FULL, "pointer-events": keyword("none")}, fit="fill")
        doc.bind("create-movie.image", "create-movie", "image", arena_value("", {"state": "create.movie"}))

        # createserver.menu draws the map inside two consecutive one-unit
        # cyan frames. Scale the pair together, leaving room for the host's
        # settings beside it. Never crop the levelshot to the Q4 banner.
        scale = {"op": "select", "args": [portrait, .5, {"op": "select", "args": [vr_cond, .75, .625]}]}

        def extent(ja, jo):
            return {"op": "*", "args": [scale, {"op": "select", "args": [academy, ja, jo]}]}

        media = []
        for kind in ("shot", "movie"):
            ident = "arena-preview-" + kind
            media.append(picture(ident, "", {**FULL, "pointer-events": keyword("none")}, fit="fill"))
            doc.bind(ident + ".image", ident, "image", arena_value({"state": "create." + kind}, ""))
        preview = group("arena-preview", {
            **absolute(left=8, top=6, width=120, height=90), "pointer-events": keyword("none"),
            "box-sizing": keyword("content-box"), "border-width": length(2),
            "border-color": colour([.265, .824, .886, .25]),
        }, media)
        show_when(doc, preview, arena)
        doc.bind("arena-preview.width", "arena-preview", "width", extent(210, 190))
        doc.bind("arena-preview.height", "arena-preview", "height", extent(158, 141))
        doc.bind("arena-preview.border", "arena-preview", "border-width", {"op": "*", "args": [2, scale]})
        doc.bind("arena-preview.inset", "create-hero-overlay", "padding-left",
                 arena_value({"op": "+", "args": [18, extent(214, 194)]}, 12))

    mode = bindings["create-pill-mode-text.text"]
    mode["value"] = _sel(_s("create.draft.duelChoice"), _s("create.draft.duelMode"), mode["value"])
    frame, scrim = nodes["create-shot-frame"], nodes["create-hero-scrim"]
    with _before(doc, "layout.create-shot-back.height"):
        for layer in (frame, scrim):
            layer["properties"]["display"] = keyword("block")
            doc.bind(layer["id"] + ".visible", layer["id"], "display", arena_value("none", "block"))

    nodes["create-shot-back"]["children"][1:1] = [movie, preview]


def _map_row(doc, nodes, bindings, timelines, index, vr_cond):
    ident = f"map-{index}"
    inner = nodes[ident + "-inner"]
    name_key = f"create.map{index}"
    title_key = name_key + ".title"
    doc.state[title_key] = {"type": "string", "initial": ""}
    height = bindings[ident + ".height"]["value"]["args"]
    is_tile, _, list_h = height
    selected = doc.events[f"mapRow{index}"][0]["else"][0]["condition"]
    with _before(doc, ident + ".display"):
        # createserver.menu FEEDER_ALLMAPS. Draw the original text-only row for
        # converted arenas. The tile view and cycle builder retain their badges.
        academy = {"op": "==", "args": [{"state": title_key}, "jk3"]}
        arena = {"op": "||", "args": [academy, {"op": "==", "args": [{"state": title_key}, "jk2"]}]}
        compact = {"op": "&&", "args": [arena, {"op": "&&", "args": [
            {"op": "!", "args": [is_tile]}, {"op": "!=", "args": [{"state": "create.tab"}, len(CREATE_TABS)]}]}]}
        classic = f"{ident}-classic"
        doc.bind(f"{ident}-inner.display", inner["id"], "display", {"op": "select", "args": [compact, "none", "block"]})
        row_title = label(classic + "-name", PLACEHOLDER, {
            **absolute(left=9, right=3, top=0, bottom=0), **typeface("profont", 15.75, 30, [.65, .65, 1, 1]),
            "white-space": keyword("nowrap"), "overflow": keyword("hidden"), "text-overflow": keyword("ellipsis"),
            "pointer-events": keyword("none"),
        })
        doc.bind(classic + ".name", row_title["id"], "text", {"state": name_key})
        doc.bind(classic + ".ink", row_title["id"], "color", [
            {"op": "select", "args": [academy, ja, jo]} for ja, jo in ((.615, .65), (.615, .65), (.956, 1))] + [1])
        highlight = group(classic + "-selected", {
            **FULL, "display": keyword("none"), "background-color": colour([.25, .464, .578, .5]), "pointer-events": keyword("none"),
        }, [])
        doc.bind(classic + ".selected", highlight["id"], "display", {"op": "select", "args": [selected, "block", "none"]})
        outline = group(classic + "-outline", {
            **FULL, "border-width": length(1), "border-color": colour([.79, .64, .22, 1]),
            "opacity": number(0), "pointer-events": keyword("none"),
        }, [])
        classic_row = group(classic, {
            "position": keyword("relative"), "display": keyword("none"), "width": length(100, "%"), "height": length(100, "%"),
            "background-color": colour([0, 0, .5, .25]), "pointer-events": keyword("none"),
        }, [highlight, row_title, outline])
        doc.bind(classic + ".display", classic, "display", {"op": "select", "args": [compact, "block", "none"]})
        doc.bind(classic + ".bg", classic, "background-color", [0, 0, .5, {"op": "select", "args": [academy, .75, .25]}])

    nodes[ident]["children"].append(classic_row)
    pick = doc.events[f"mapRow{index}"][0]["else"][0]
    doc.events["onRightClick::" + ident] = [{"op": "if", "condition": compact, "then": pick["else"]}]
    pick["condition"] = _and(selected, _not(compact))
    for state, opacity in (("default", 0), ("hover", .5), ("focus", 1), ("pressed", 1), ("disabled", 0)):
        tracks = timelines[ident + "." + state]["tracks"]
        keys = [{**key, "value": number(opacity)} for key in tracks[0]["keys"]]
        tracks.insert(2, {"node": outline["id"], "property": "opacity", "keys": keys})
    height[2] = _sel(compact, _sel(vr_cond, list_h, text_times(30.0)), list_h)
    bindings[ident + ".padding-bottom"]["value"]["args"][2] = _sel(compact, 0.0, 3.0)


def _settings(doc, nodes):
    width, value_x, row_h = U * OPTIONS[2], U * VALUE_X, U * ROW_PITCH
    rows = nodes["create-options"]["children"]
    by_state = {key: nodes["create-" + key + "_marked"]
                for key in ("maxplayers", "bots", "fraglimit", "capturelimit", "timelimit", "botskill")}
    match = _eq(_s("create.tab"), 0)
    draft = arena_draft(doc, width)
    arena_limits(doc, width, value_x, row_h, rows, by_state, match)
    # Keep the native selector for ordinary maps. The arena ownerdraw
    # publishes its own localized names from the chosen game's string table.
    skill_row = by_state["botskill"]["id"]
    binding = next(item for item in doc.bindings if item["node"] == skill_row and item["property"] == "display")
    binding["value"] = {"op": "select", "args": [{"state": "create.draft"}, "none", binding["value"]]}
    show_when(doc, draft, {"op": "&&", "args": [{"state": "create.draft"}, match]})
    rows.insert(rows.index(by_state["botskill"]) + 1, draft)


def _initial_focus(doc, stock, visible, classic):
    # Entrance timelines also append onActivate commands. Replace only the
    # inherited focus step so a hidden control never receives initial focus.
    steps = doc.events["onActivate"]
    index = steps.index({"op": "focus", "control": stock})
    steps[index] = {"op": "if", "condition": visible, "then": classic, "else": [steps[index]]}


def _bot_picker(doc, nodes):
    # One roster for all sixteen host slots and Academy's Quick Bots.
    doc.state["create.botOpen"] = {"type": "boolean", "initial": False}
    for key in ("create.botCount", "create.botSlot", "create.botValue"):
        doc.state[key] = {"type": "number", "initial": 0}
    for i in range(1, 66):
        doc.state[f"create.bot{i}"] = {"type": "string", "initial": ""}
    for slot in range(1, 17):
        key = f"create.draft{slot}.index"
        doc.state[key] = {"type": "number", "initial": 1}
        event = f"jkBotPick{slot}"
        for prefix in ("host-slot", "quick-bot"):
            nodes[prefix + str(slot)]["control"]["event"] = event
        doc.events[event] = [{"op": "if", "condition": _eq(_s("create.botCount"), 0),
                              "then": [{"op": "call", "event": f"draft{slot}Next"}],
                              "else": [{"op": "setState", "values": {"create.botSlot": slot,
                                        "create.botValue": _s(key), "create.botOpen": True}}]}]
    doc.events["jkBotDone"] = [{"op": "setState", "values": {"create.botOpen": False, "create.botSlot": 0}}]
    # Quick Bots is itself a modal. Its picker must be a descendant so
    # closing it restores the exact slot and leaves that popup active.
    quick = _s("quickBots.visible")
    nodes["quick-bots"]["children"].append(_bot_sheet(doc, "quick-picker", quick))
    return _bot_sheet(doc, "jk-bot", _not(quick))


def _bot_sheet(doc, prefix, visible):
    name = prefix + "-choice"
    parts = []
    control = dropdown(doc, prefix + "-sheet", name, "jkBot",
                       [(_s(f"create.bot{i}"), i) for i in range(1, 66)], _s("create.botValue"),
                       parts, _choice_caption, bounds=(5, 176))
    control.update(optionCount=_s("create.botCount"), label="#str_231231")

    def row(ident, top, children, spec):
        spec["states"] = doc.states(ident, {state: [(ident, "opacity", number(alpha))] for state, alpha in
                                    (("default", .82), ("disabled", .45), ("hover", 1), ("focus", 1), ("pressed", 1))})
        return group(ident, {**absolute(top=top, width=300, height=32), "left": length(50, "%"),
                             "margin-left": length(-150), "opacity": number(1),
                             "background-color": colour([.08, .15, .41, 1])}, children, control=spec)

    accept = _choice_caption(prefix + "-close-label", 42926, FULL, [1, .7, .12, 1], 17, "center")
    sheet = group(prefix + "-sheet", {**FULL, "background-color": colour([0, 0, .1, .76])},
                  [row(name, 265, parts, control), row(prefix + "-close", 480, [accept],
                   {"role": "button", "event": "jkBotDone", "label": "#str_42926"})],
                  modal={"initialFocus": name, "back": "jkBotDone"})
    show_when(doc, sheet, _and(visible, _s("create.botOpen")))
    return sheet


def _create():
    result = create_server_document()
    doc = extend(result)
    nodes = _nodes(result)
    doc.state["create.movie"] = {"type": "string", "initial": ""}
    bindings = {binding["id"]: binding for binding in doc.bindings}
    timelines = {timeline["id"]: timeline for timeline in doc.timelines.items}
    vr_cond = variant_is(doc, "vr")
    _hero(doc, nodes, bindings, vr_cond)
    for index in range(MAP_ROWS):
        _map_row(doc, nodes, bindings, timelines, index, vr_cond)
    _insert_before(doc.state, {
        "create.selected_name": {"create.movie": doc.state["create.movie"]},
        **{f"create.map{i}": {f"create.map{i}.title": doc.state[f"create.map{i}.title"]} for i in range(MAP_ROWS)},
    })
    _insert_before(doc.events, {f"mapRow{i}": {f"onRightClick::map-{i}": doc.events[f"onRightClick::map-{i}"]}
                                for i in range(MAP_ROWS)})
    with (_before(doc, "create-tabs.display", "options_scroll.default"),
          _declare_before(doc.state, "prompt.swapped"),
          _declare_before(doc.actions, "createBanPick"),
          _declare_before(doc.events, "cyclePick0")):
        _settings(doc, nodes)
    result["detail"] = doc.detail
    modals = _or(_s("create.botOpen"), _or(_s("quickBots.visible"), _s("advanced.visible")))
    for event in ("onTabNext", "onTabPrevious", "onViewButton"):
        condition = doc.events[event][0]["condition"]
        condition["args"][0] = _or(condition["args"][0], modals)
    with _before(doc, "text.crumb.font-size", "arrive"), _declare_before(doc.events, "onActivate"):
        popups = [arena_popup(doc), arena_popup(doc, advanced=True), arena_popup(doc, advanced=True, outcast=True)]
    doc.events["onActivate"][-2]["values"].update({"quickBots.visible": False, "advanced.visible": False,
                                                  "create.botOpen": False, "create.botSlot": 0})
    children = result["root"]["children"]
    index = children.index(nodes["banModal"])
    stock = children[:index]
    doc.state["create.extended"] = {"type": "boolean", "initial": False}
    doc.state["create.solo"] = {"type": "boolean", "initial": False}
    doc.state["create.soloRules"] = {"type": "boolean", "initial": False}
    solo = _s("create.solo")
    classic = _and(_s("create.draft.numeric"), _ne(_s("create.host.label0"), ""))
    visible = _or(solo, _and(classic, _not(_s("create.extended"))))
    host = _classic_host(doc, visible)
    _initial_focus(doc, "create_start", visible, [
        {"op": "if", "condition": solo,
         "then": [{"op": "setState", "values": {"create.soloRules": False}},
                  {"op": "focus", "control": "solo-mode"}],
         "else": [{"op": "focus", "control": "host-mode"}]}])
    doc.events["hostExtended"] = [{"op": "setState", "values": {"create.extended": True}},
                                  {"op": "focus", "control": "create_start"}]
    doc.events["onBack"] = [{"op": "if", "condition": _and(classic, _s("create.extended")),
                             "then": [{"op": "setState", "values": {"create.extended": False}},
                                      {"op": "focus", "control": "host-view"}], "else": doc.events["onBack"]}]
    doc.events["onBack"] = [{"op": "if", "condition": solo, "then": [
        {"op": "if", "condition": _s("create.soloRules"), "then": [
            {"op": "setState", "values": {"create.soloRules": False}},
            {"op": "focus", "control": "solo-mode"}], "else": [{"op": "action", "action": "back"}]}],
        "else": doc.events["onBack"]}]
    doc.events["onDeactivate"].append({"op": "setState", "values": {"create.extended": False, "create.soloRules": False}})
    doc.bind("host-screen.visible", "host-screen", "display", _sel(visible, "block", "none"))
    for node in stock:
        ident = node["id"]
        props = node["properties"]
        props.setdefault("display", keyword("block"))
        doc.bind(ident+".stock", ident, "display", _sel(visible, "none", "block"))

    children.insert(index, host)
    children.extend(popups)
    children.append(_bot_picker(doc, _nodes(result)))
    return dedupe_symbols(result)


def _join():
    result = join_game_document()
    doc = extend(result)
    nodes = _nodes(result)
    # Stock has already hoisted repeated vectors. Recompute the numbered
    # symbols in final document order after inserting the browser artwork.
    for node in nodes.values():
        symbol = node.get("symbol", "")
        if symbol.startswith("s") and symbol[1:].isdigit():
            node["paths"] = doc.symbols[node.pop("symbol")]
    for symbol in list(doc.symbols):
        if symbol.startswith("s") and symbol[1:].isdigit():
            del doc.symbols[symbol]
    with _declare_before(doc.state, "join.find"):
        for field in ("available", "academy", "open"):
            doc.state["join.info." + field] = {"type": "boolean", "initial": False}
        doc.state["join.classic"] = {"type": "boolean", "initial": False}
    quiet = _and(_and(_not(_s("joinIpModal.visible")), _not(_s("join.info.open"))),
                 _and(_not(_s("join.password.open")), _and(_not(_s("join.newFavorite.open")), _not(_s("join.lookup.open")))))

    for event in ("onSecondary", "onTertiary", "onViewButton", "onTabNext", "onTabPrevious"):
        doc.events[event][0]["condition"] = quiet
    for event in ("onLeftStick", "onRightStick"):
        doc.events[event][0]["condition"]["args"][0] = quiet
    with _before(doc, "prompt-231042-cap.display", "prompts-lead.default"):
        nodes["join-stage"]["children"].append(_classic_join_actions(doc))
    with (_before(doc, "text.crumb.font-size", "arrive"),
          _declare_before(doc.state, "tooltip.text"),
          _declare_before(doc.events, "onActivate")):
        dialogs = _server_dialogs(doc)
        doc.state["join.extended"] = {"type": "boolean", "initial": False}
        visible = _and(_s("join.classic"), _and(_not(_s("join.extended")), _ne(_s("join.browser.label0"), "")))
        browser = _classic_browser(doc, visible)
        doc.events["arenaExtended"] = [{"op": "setState", "values": {"join.extended": True}},
                                       {"op": "focus", "control": "join_newlist"}]
        doc.events["arenaClassic"] = [{"op": "setState", "values": {"join.extended": False}},
                                      {"op": "focus", "control": "arena-scan"}]
        doc.events["onBack"] = [{"op": "if", "condition": _and(_s("join.extended"), _s("join.classic")),
                                 "then": [{"op": "call", "event": "arenaClassic"}], "else": [{"op": "action", "action": "back"}]}]
        doc.bind("arena-screen.visible", "arena-screen", "display", _sel(visible, "block", "none"))
        doc.bind("join-stage-wrap.visible", "join-stage-wrap", "display", _sel(visible, "none", "flex"))
        for row in range(JOIN_ROWS):
            doc.events[f"joinFocus{row}"] = [{"op": "if", "condition": visible,
                "then": [{"op": "focus", "control": f"server-{row}-classic"}],
                "else": [{"op": "focus", "control": f"server-{row}"}]}]
    _insert_before(doc.events, {"onActivate": {f"joinFocus{i}": doc.events[f"joinFocus{i}"]
                                                for i in range(JOIN_ROWS)}})

    nodes["join-panel"]["children"].append(browser)
    _initial_focus(doc, "join_newlist", visible, [{"op": "focus", "control": "arena-scan"}])
    doc.events["onDeactivate"].append({"op": "setState", "values": {"join.extended": False}})
    for dismiss in ("joinPasswordClear", "joinFavoriteDismiss", "joinLookupHide"):
        doc.events["onDeactivate"].append({"op": "call", "event": dismiss})
    children = result["root"]["children"]
    trim = [nodes[name] for name in ("band-top", "band-bottom", "titles")]
    for item in trim:
        children.remove(item)
    furniture = group("join-furniture", {**FULL, "display": keyword("block"), "pointer-events": keyword("none")}, trim)
    with _before(doc, "tooltip-text.text"):
        doc.bind("join-furniture.visible", "join-furniture", "display", _sel(visible, "none", "block"))
    children.insert(children.index(nodes["joinIpModal"]), furniture)
    tooltip = children.index(nodes["tooltip"])
    children[tooltip:tooltip] = dialogs
    return dedupe_symbols(result)


def _play():
    result = multiplayer_document()
    doc = extend(result)
    stock = result["root"]["children"]
    returns = [ident for ident, *_ in DEEPER] + ["setup"]
    play = classic_play(doc, stock, returns)
    fit_narrow({"root": play, "canvas": {}})
    stock.append(play)
    if not doc.symbols:
        del result["symbols"]
    return result


def _welcome(touch=False):
    result = touch_mp_welcome() if touch else welcome_document()
    _insert_before(result["state"], {"mp.settings.name": {"mp.crosshair_count": {"type": "number", "initial": CROSSHAIRS}}})
    # Keep native tab state, team eligibility and touch hit areas on the same
    # controls. Only substitute the frame and focus artwork in Classic.
    doc = extend(result)
    doc.state["jk.welcome"] = {"type": "boolean", "initial": False}
    for ident, node in _nodes(result).items():
        if node["type"] != "vector":
            continue
        if ident == "card-frame":
            props = {"background-color": colour([0, .02, .19, .94]), "border-width": length(U),
                     "border-color": colour([.24, .52, .87, 1]), "box-sizing": keyword("border-box")}
        elif ident in ("header-rule", "header-wash", "tab-wash") or (
                ident.startswith(("tab-", "join-")) and ident.endswith(("-active", "-focus", "-plate"))):
            props = {"background-color": colour([.11, .26, .55, .46])} if ident.endswith("-plate") else None
        else:
            continue
        bounds = {**FULL, "pointer-events": keyword("none")}
        stock = dict(node, id=ident + "-stock", properties=bounds)
        classic = (group(ident + "-classic", {**bounds, **props}) if props else
                   classic_highlight(ident + "-classic", bounds))
        children = [stock, classic]
        wrapper = group(ident, node["properties"], children)
        node.clear()
        node.update(wrapper)
        for child in children:
            on, off = ("block", "none") if child is classic else ("none", "block")
            child["properties"]["display"] = keyword(off)
            doc.bind(child["id"] + ".show", child["id"], "display", _sel(_s("jk.welcome"), on, off))
    _nodes(result)["settings-crosshair"]["control"]["maximumValue"] = _s("mp.crosshair_count")
    return result


def _message():
    result = message_box_document()
    doc = extend(result)
    modal, = result["root"]["children"]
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

    result["root"]["children"] = [standard, stage, outside, _retry(doc, False), _retry(doc, True)]
    if not doc.symbols:
        del result["symbols"]
    return fit_narrow(result)


def documents() -> dict:
    return {"createserver": _create(), "joingame": _join(), "multiplayer": _play(),
            "mp_welcome": _welcome(), "touch_mp_welcome": _welcome(touch=True),
            "msgbox": _message(), "connect": connection_document()}
