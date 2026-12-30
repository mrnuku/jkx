# Copyright (C) 2026 JKX
"""Classic campaign selection on the retained Single Player page."""

from build_retained_screens import (FULL, absolute, colour, group, keyword, label, length,
                                    number, picture, track, transform, typeface)
from retained_join_game import _and, _eq, _not, _s, _sel
from composition import match_number_row
from scrollbar import classic_scrollbar
import academy as academy_ui
import classic_menu
from slider import slider_part


ARENA_EMBLEMS = ((-77, 84, 248, 248), (-18, 168, 248, 248))


def _emblem(doc, ident, visible, box):
    # Both Outcast Item_Model_Paint paths set yaw to refdef.time / 20.
    # The converter computes the view origin from MD3 frame zero.
    doc.state.setdefault("motion_reduced", {"type": "boolean", "initial": False,
                                            "cvar": "ui_retainedReducedMotion"})
    doc.bind(ident + ".visible", ident, "display", _sel(_and(visible, _not(_eq(_s("jk.logo"), ""))), "block", "none"))
    return {"id": ident, "type": "model",
            "properties": {**box, "display": keyword("none"), "pointer-events": keyword("none")},
            "scene": {"parts": [{"model": _s("jk.logo")}], "lights": [], "camera": [0, 0, 0],
                      "origin": [_s("jk.logo" + axis) for axis in "XYZ"],
                      "rotation": [0, 0, 0], "rotationSpeed": _sel(_s("motion_reduced"), 0, 20), "fov": 45}}

OUTCAST = [
    ("menu3", 30, 0, 90, 480), ("menu4", 143, 12, 470, 93),
    ("menu2", -425, -185, 1000, 1000), ("menu2b", -225, 15, 600, 600),
]
ARENA = [
    ("menu3", 15, 0, 60, 480), ("menu3r", 75, 0, 60, 480),
    ("menu4", 143, 12, 470, 93), ("menu2", -255, -50, 600, 600), ("menu2r", -195, 35, 600, 600),
    ("menu2b", -155, 50, 400, 400), ("menu2br", -95, 135, 400, 400),
]


def outcast_art(doc, ident, visible, mp=False):
    """Keep the original flares, logo and rule registered to the same viewport."""
    import build_retained_screens as ui
    from panels import artwork, rect
    layers = []
    for shader, *box in (ARENA if mp else OUTCAST):
        if shader in ("menu3", "menu3r"):
            layers.append(classic_menu.outcast_beam(ident + "-" + shader, box, shader == "menu3r"))
            continue
        if shader == "menu2b":
            frames = ARENA_EMBLEMS if mp else [(-122, 49, 398, 398)]
            for index, frame in enumerate(frames):
                layers.append(_emblem(doc, f"{ident}-logo{index}", visible, rect(*frame)))
        node = artwork(ident + "-" + shader, "", box)
        if shader in ("menu2b", "menu2br"):
            node["properties"]["image-color"] = ui.colour([.3, .3, .3, 1])
        doc.bind(node["id"] + ".source", node["id"], "image",
                 _sel(visible, "q4-decl/jk2/controls/" + shader, ""))
        layers.append(node)
    # Only the upper half of the 500 by 4 header_line has coverage.
    layers.append(ui.vector(ident + "-line", {**rect(125, 136, 500, 2), "pointer-events": ui.keyword("none")},
                            [ui.path("line", [(0, 0), (750, 0), (750, 3), (0, 3)],
                                     fill=ui.solid([0, .447, .792, .431]))]))
    return layers


# Both retail main.menu documents layer the side windows above the video.
ACADEMY_TITLE_ART = [
    ("menu_side_text", 0, 0, 160, 480),
    ("menu_side_text_right", 480, 0, 160, 480), ("main_background", 0, 0, 640, 480),
    ("main_ring", 193, 145, 256, 256), ("main_centerwindow", 156, 154, 320, 240),
    ("main_leftwindow", 0, 150, 320, 240), ("main_rightwindow", 320, 150, 320, 240),
    ("jediacademy", 107, 8, 428, 112),
]


def _logo_state(doc):
    doc.state["jk.logo"] = {"type": "string", "initial": ""}
    for axis in "XYZ":
        doc.state["jk.logo" + axis] = {"type": "number", "initial": 0}


def _encounters(doc):
    """Keep the rank selection while the modifier panel owns input."""
    doc.state["jk.modifiers"] = {"type": "boolean", "initial": False}
    doc.state["ui.numberDraftsPending"] = {"type": "boolean", "initial": False}
    doc.actions["editSeed"] = {"operation": "ui.numberDrafts.focus", "arguments": {}}
    doc.events["jk-refocusModifiers"] = [{"op": "if", "condition": _s("jk.academy"),
                                          "then": [{"op": "focus", "control": "jk3-modifiers"}],
                                          "else": [{"op": "focus", "control": "jk2-modifiers"}]}]
    doc.events["jk-modifiers"] = [{"op": "setState", "values": {"jk.route": "modifiers"}},
                                  {"op": "action", "action": "campaignMenu"}]
    doc.events["jk-applyModifiers"] = [{
        "op": "if", "condition": _s("ui.numberDraftsPending"),
        "then": [{"op": "action", "action": "editSeed"}],
        "else": [{"op": "setState", "values": {"jk.route": "applyModifiers"}},
                 {"op": "action", "action": "campaignMenu"}]}]
    for event in ("jkShow", "jkHide", "onDeactivate"):
        doc.events[event].append({"op": "setState", "values": {"jk.modifiers": False}})

    def caption(name, key, box, color, size=17, align="center"):
        return label(name, f"#str_{key}", {"white-space": keyword("nowrap"), "overflow": keyword("hidden"),
                     "text-overflow": keyword("ellipsis"), **box, **typeface("profont", size, 27, color),
                     "text-align": keyword(align), "pointer-events": keyword("none")})

    def control(name, text):
        return classic_menu.focus_states(doc, name, text, ink, light=name + "-light")

    ink, gold = [.76, .86, 1, 1], [1, .74, .18, 1]
    panel = "encounters-panel"
    nodes = [classic_menu.highlight("encounters-band", absolute(left=0, top=20, width=660, height=42)),
             caption("encounters-heading", 989983, absolute(left=0, top=27, width=660, height=30), gold, 22)]
    for i, (field, keys) in enumerate((
            ("density", (989988, 989997, 989998, 989999)),
            ("variety", (989988, 989989, 989990)),
            ("equipment", (989991, 989989, 989992)),
            ("seed", ()))):
        name, state = "encounters-" + field, "jk." + field
        start = int(field == "density")
        doc.state[state] = {"type": "number", "initial": start}
        box = absolute(left=82, top=90 + i*50, width=495, height=30)
        # Leave space before the value column at x=282, even for long translations.
        text = caption(name + "-caption", 989984+i, absolute(left=12, top=0, width=264, height=27), ink, 14 if field == "variety" else 16, "left")
        children = [classic_menu.highlight(name + "-light", {**FULL, "opacity": number(0)}), text]
        if keys:
            entries = [(f"#str_{key}", index) for index, key in enumerate(keys, start)]
            choice = classic_menu.dropdown(doc, panel, name, name, entries, _s(state), children, caption)
            row = group(name, box, children, control={**choice, "label": f"#str_{989984+i}",
                                                      "states": control(name, text)})
        else:
            row = match_number_row(doc, name, "#str_989987", 495, 290, value=_s(state), action=name,
                                   maximum=2147483647, message="#str_43104", row_h=30, feedback=control(name, text))
            viewport, validation = row["children"][-2:]
            viewport["children"].pop(0)
            validation["properties"]["text"]["value"] = "#str_990000"
            row["properties"] = box
            row["children"] = [*children, viewport, validation]
            row["control"]["maxBytes"] = 10
        # A local draft lets the three selectors and the seed commit together.
        doc.actions[name] = {"input": "number", "operation": "ui.state.set",
                             "arguments": {"key": state, "value": {"input": "value"}}}
        nodes.append(row)
    nodes.append(caption("encounters-auto", 989996, absolute(left=80, top=290, width=480, height=27), ink, 15, "right"))
    nodes.append(caption("encounters-hint", 989994, {**absolute(left=30, top=336, width=600, height=60),
                         "white-space": keyword("normal")}, ink, 16))
    back = caption("encounters-back-label", 989995, FULL, ink, 19)
    nodes.append(group("encounters-back", absolute(left=210, top=411, width=240, height=30),
                       [classic_menu.highlight("encounters-back-light", {**FULL, "opacity": number(0)}), back],
                       control={"role": "button", "label": "#str_989995", "event": "jk-applyModifiers",
                                "states": control("encounters-back", back)}))
    frame = group(panel, {**absolute(top=130, width=660, height=460), "left": length(50, "%"),
                          "margin-left": length(-330), "background-color": colour([.015, .034, .115, .99])}, nodes)
    doc.bind("encounters.open", "encounters", "display", _sel(_s("jk.modifiers"), "block", "none"))
    return group("encounters", {**FULL, "display": keyword("none"), "background-color": colour([0, 0, 0, .68])},
                 [frame], modal={"initialFocus": "encounters-density", "back": "jk-applyModifiers"})


def new_game(doc):
    for field in ("open", "academy", "leaving"):
        doc.state["jk." + field] = {"type": "boolean", "initial": False}
    doc.state["jk.home"] = {"type": "boolean", "initial": False}
    _logo_state(doc)
    doc.state["motion_reduced"] = {"type": "boolean", "initial": False, "cvar": "ui_retainedReducedMotion"}
    doc.state["jk.preview"] = {"type": "boolean", "initial": False}
    doc.state["jk.titleStep"] = {"type": "number", "initial": 10}
    doc.state["jk.titleNext"] = {"type": "number", "initial": 0}
    doc.events["jkPreviewDone"] = [{"op": "setState", "values": {"jk.preview": False}}]
    doc.events["jk-newGame"] = [{"op": "setState", "values": {"jk.route": "rank", "jk.rank": 1, "jk.titleStep": 10}},
                                {"op": "if", "condition": _and(_s("jk.home"), _and(_s("jk.academy"), _not(_s("motion_reduced")))),
                                 "then": [{"op": "setState", "values": {"jk.preview": True, "jk.titleStep": 0,
                                                                        "jk.titleNext": 0, "jk.route": "firstRank"}},
                                          {"op": "playTimeline", "timeline": "jkFirstGame"},
                                          {"op": "playTimeline", "timeline": "jkCloseVideo"}], "else": []},
                                {"op": "setState", "values": {"jk.home": False, "jk.leaving": False}},
                                {"op": "action", "action": "campaignMenu"}]
    doc.events["jk-home"] = [{"op": "setState", "values": {"jk.home": True, "jk.route": "home"}},
                             {"op": "action", "action": "campaignMenu"}]
    doc.state["jk.rank"] = {"type": "number", "initial": 1}
    doc.state["jk.stage"] = {"type": "number", "initial": 0}
    doc.session("campaignNew", "campaignNew")
    doc.session("campaignMenu", "campaignMenu")
    doc.state["jk.route"] = {"type": "string", "initial": ""}
    doc.events["jkRankShow"] = [{"op": "setState", "values": {"jk.rank": 1, "jk.home": False, "jk.leaving": False, "jk.stage": 0}}]
    doc.events["jkQuitShow"] = [{"op": "setState", "values": {"jk.leaving": True, "jk.stage": 0}}]
    doc.events["jkQuitHide"] = [{"op": "setState", "values": {"jk.leaving": False, "jk.home": True}}]
    for route in ("loadGame", "settings", "controls", "exit", "back", "cancel", "stay", "confirmExit"):
        doc.events["jk-" + route] = [{"op": "setState", "values": {"jk.route": route}},
                                     {"op": "action", "action": "campaignMenu"}]
    for event, changes in (("jkShow", {"jk.open": True, "jk.home": True}), ("jkHide", {"jk.open": False, "jk.home": False, "jk.leaving": False})):
        doc.events[event] = [{"op": "setState", "values": changes}]
    for event in ("jkHide", "jk-home", "jkRankShow", "jkQuitShow"):
        doc.events[event].append({"op": "setState", "values": {"jk.titleStep": 10}})
        doc.events[event].extend([{"op": "cancelTimeline", "timeline": name, "policy": "base"}
                                  for name in ("jkFirstGame", "jkCloseVideo")])
        doc.events[event].extend(doc.events["jkPreviewDone"])
    doc.events["onDeactivate"].extend(doc.events["jkHide"])
    opened = _s("jk.open")
    academy = _s("jk.academy")

    def rect(x, y, w, h):
        return absolute(left=x * 1.5, top=y * 1.5, width=w * 1.5, height=h * 1.5)

    def image(node, path, props, visible):
        art = picture(node, "", {**props, "pointer-events": keyword("none")}, fit="fill")
        doc.bind(node + ".image", node, "image", _sel(visible, path, ""))
        return art

    def descriptions(title, page):
        # The retained page already publishes the pointer or keyboard subject.
        # Reserve 0 and 1 for the underlying Campaign and Arena summaries.
        ja = title == "jk3"
        front = 91210900 if ja else 90070900
        pause = 91209400 if ja else 90069400
        descriptions = [front + 1, pause + 3, pause + 5, pause + 7, pause + 9]
        if page == "jaden":
            descriptions.extend([91208042, 91208060, 91208046, 91208048, 91208050, 91208069, 91208073])
        elif page == "weapon":
            descriptions.extend([91200547, 91200550, 91208069, front + 14])
        elif page == "new":
            descriptions.extend(range(front + 2, front + 7))
            if ja:
                descriptions.append(front + 8)
        nodes = []
        for subject, key in enumerate(descriptions, 2):
            name = f"{title}-{page}-description{subject}"
            style = typeface("profont", 18 if ja else 15, 25, [1, .682, 0, .8] if ja else [.235, .882, .847, 1])
            props = {**rect(10 if ja else 125, 422 if page in ("weapon", "jaden") else 416 if ja else 415, 620 if ja else 500, 22), **style,
                     "opacity": number(0), "pointer-events": keyword("none"), "text-align": keyword("center")}
            nodes.append(label(name, "#str_" + str(key), props))
            visible = _eq(_s("summary.section"), subject)
            if page == "jaden" and 9 <= subject <= 11:
                # The four visible part slots belong to whichever list is open.
                visible = _sel(_eq(_s("summary.section"), 14), _eq(_s("jk.tab"), subject - 9), visible)
            doc.bind(name + ".opacity", name, "opacity", _sel(visible, 1, 0))
        return nodes

    def navigation(title, page, show):
        # The first-run Academy page moves the standard row to the side strips.
        ja = title == "jk3"
        positions = ([(170, 16), (340, 16), (502, 16)] if page not in ("new", "main") else
                     [(36, 310), (456, 212), (456, 310)] if ja else [(245, 115), (375, 115), (505, 115)])
        positions.append((255 if ja else 115, 444))
        routes = ["loadGame", "controls", "settings", "exit"]
        if ja and page != "main":
            y = 126 if page in ("new", "quit") else 16
            positions = [(x, y) for x in (7, 170, 340, 502)]
            routes = ["newGame", "loadGame", "controls", "settings"]
        elif page == "quit":
            positions = [(7, 126), (170, 126), (340, 126), (502, 126)] if ja else [(x, 115) for x in (115, 245, 375, 505)]
            routes = ["newGame", "loadGame", "controls", "settings"]
        if ja and page in ("new", "jaden", "weapon"):
            routes.append("exit")
            positions.append((255, 444))
        if page == "main" or (not ja and page == "new"):
            routes.insert(0, "newGame")
            positions.insert(0, (36, 212) if ja else (115, 115))
        nodes = []
        for route, (x, y) in zip(routes, positions):
            i = ("newGame", "loadGame", "controls", "settings", "exit").index(route) - 1
            name = f"{title}-{page}-{route}"
            key = "#str_" + str((91209402 if ja else 90069402) + i * 2)
            if i == -1:
                key = "#str_91210900" if ja else "#str_90070900"
            # main.menu moves one highlight around the side strips. Its
            # authored glow extends past the hit rectangle on both sides.
            area = rect(-20 if x == 36 else -40, -4 if i == 3 else -2, 210, 32) if ja and page == "main" else FULL
            glyph = classic_menu.highlight(name + "-glow", {**area, "opacity": number(0)})
            ink = [1, .682, 0, 1] if ja else [.64, .65, 1, 1]
            active = i == -1 and page not in ("main", "quit")
            if active:
                ink = [1, 1, 1, 1]
            caption = label(name + "-title", key, {**FULL, **typeface("profont", 20, 36, ink),
                            "text-align": keyword("center"), "pointer-events": keyword("none")})
            layers = [glyph, caption]
            if ja and page == "main" and i < 3:
                layers.append(label(name + "-echo", key, {**rect(-8 if i == 1 else 0, -18, 146 if i == 1 else 130, 24),
                              **typeface("profont", 14, 30, [.02, 0, .33, 1] if page == "main" else [.79, .64, .22, .2]), "opacity": number(0),
                              "text-align": keyword("center"), "pointer-events": keyword("none")}))
            states = {}
            for state in ("default", "hover", "focus", "pressed", "disabled"):
                hot = state in ("hover", "focus", "pressed")
                states[state] = [(glyph["id"], "opacity", number(1 if hot else 0)),
                                 (caption["id"], "color", colour([1, 1, 1, 1] if hot else ink))]
                if len(layers) == 3:
                    states[state].append((layers[2]["id"], "opacity", number(1 if hot else 0)))
            if active:
                nodes.append(group(name, rect(x, y, 130, 24), layers))
                continue
            nodes.append(group(name, rect(x, y, 130, 24), layers, control={
                "role": "button", "label": key, "event": "jk-" + route, "detail": i + 3,
                "states": doc.states(name, states)}))
        if page in ("main", "new", "jaden", "weapon"):
            nodes.extend(descriptions(title, page))
        return nodes

    panels = []
    for ja in (False, True):
        title = "jk3" if ja else "jk2"
        selected = _and(_eq(_s("jk.stage"), 0), _and(opened, academy if ja else _not(academy)))
        leaving = _and(selected, _s("jk.leaving"))
        selected = _and(selected, _not(_s("jk.leaving")))
        main = _and(selected, _s("jk.home"))
        show = _and(selected, _not(_s("jk.home")))
        ink = [1, .682, 0, 1] if ja else [.65, .65, 1, 1]
        prefix = "q4-decl/" + title + "/controls/"
        if not ja:
            # One rotating emblem stays in place across main, rank and quit.
            active = _and(opened, _not(academy))
            scenery = group("jk2-scenery", {**FULL, "display": keyword("none"), "pointer-events": keyword("none")},
                            [classic_menu.outcast_sky("jk2-sky"),
                             group("jk2-art", classic_menu.canvas(clip=False), outcast_art(doc, "jk2-art", active))])
            doc.bind("jk2.scenery", "jk2-scenery", "display", _sel(active, "block", "none"))
            panels.append(scenery)
        if ja:
            # main.menu and newgame_first.menu reference one videologo shader.
            # Keep its silent loop alive as the window shrinks into the ring.
            playing = _and(selected, _sel(_s("jk.home"), True, _s("jk.preview")))
            blue = image("jk3-main_centerblue", prefix + "main_centerblue", rect(156, 154, 320, 240), show)
            video = image("jk3-videologo", "video/jk3/ja01.roq", rect(200, 144, 256, 256), playing)
            video = academy_ui.movie_window(video)
            video["properties"]["transform"] = transform()
            scene = group("jk3-backdrop", {**classic_menu.canvas(), "pointer-events": keyword("none")},
                          [blue, video])
            panels.append(group("jk3-movie", {**FULL, "display": keyword("none"), "pointer-events": keyword("none"),
                                "background-color": colour([0, 0, 0, 1])}, [academy_ui.sky("jk3-movie-sky"), scene]))
            doc.bind("jk3.backdrop", "jk3-movie", "display", _sel(selected, "block", "none"))
        home = ACADEMY_TITLE_ART if ja else []
        front = [image(title + "-main-" + name, prefix + name,
                       rect(x, y, w, h), main) for name, x, y, w, h in home
                 if not ja or name not in ("main_ring", "main_centerwindow", "main_leftwindow", "main_rightwindow")]
        if ja:
            front.extend([academy_ui.projector(doc, "jk3-main-main_ring", True),
                          academy_ui.projector(doc, "jk3-main-main_centerwindow", False),
                          academy_ui.wings("jk3-main-main_leftwindow")])
        front.extend(navigation(title, "main", main))
        canvas = group(title + "-main-frame", classic_menu.canvas(), front)
        panels.append(group(title + "-main", {**FULL, "display": keyword("none")},
                            [canvas], modal={"initialFocus": title + "-main-newGame", "back": "jk-cancel"}))
        doc.bind(title + ".main", title + "-main", "display", _sel(main, "block", "none"))
        layers = [
            ("menu_side_text", 0, 0, 160, 480),
            ("menu_side_text_right", 480, 0, 160, 480), ("main_background", 0, 0, 640, 480),
            ("menu_boxes_left", 0, 50, 320, 160),
            ("menu_boxes_right", 320, 50, 320, 160), ("jediacademy", 107, 8, 428, 112),
            ("menu_blendbox", 100, 164, 440, 16),
        ] if ja else [("menu_blendbox", 150, 145, 450, 16)]
        if ja:
            nodes = [image(title + "-" + name, prefix + name, rect(x, y, w, h), show)
                     for name, x, y, w, h in layers]
            nodes[-1]["properties"]["opacity"] = number(1)
            nodes.insert(0, academy_ui.closing_frame(doc))
            _first_game(doc)
        else:
            nodes = [classic_menu.highlight("jk2-menu_blendbox", rect(*layers[-1][1:]))]
        nodes.append(label(title + "-heading", "#str_91210907" if ja else "#str_90070907",
                           {**rect(*layers[-1][1:]), **typeface("profont", 18, 24, [.549, .854, 1, 1] if ja else [1, 1, 1, 1]),
                            "text-align": keyword("center")}))

        if ja:
            nodes[-1]["properties"]["opacity"] = number(1)

        def button(name, key, box, event, rank=None, visible=show):
            ident = title + "-" + name
            bg = classic_menu.highlight(ident + "-bg", {**FULL, "opacity": number(0)})
            text = label(ident + "-text", key, {**FULL, **typeface("profont", 20, box[3] * 1.5, ink),
                                               "text-align": keyword("center"), "pointer-events": keyword("none")})
            children = [bg, text]
            if rank is not None:
                # diff1_frame through diff4_frame belong to the selected skill.
                # Focus changes text colour without changing the saved selection.
                selected = _eq(_s("jk.rank"), rank)
                doc.bind(ident + ".chosen", bg["id"], "opacity", _sel(selected, 1, 0))
                white = label(ident + "-chosen", key, {**text["properties"], "color": colour([1, 1, 1, 1]),
                                                       "opacity": number(0)})
                text["properties"]["opacity"] = number(1)
                doc.bind(ident + ".plain", text["id"], "opacity", _sel(selected, 0, 1))
                doc.bind(ident + ".white", white["id"], "opacity", _sel(selected, 1, 0))
                children.append(white)
                doc.events[event] = [{"op": "setState", "values": {"jk.rank": rank, "jk.route": "rank"}},
                                     {"op": "action", "action": "campaignMenu"}]
            states = doc.states(ident, {
                state: ([(bg["id"], "opacity", number(1 if hot else 0))] if rank is None else [])
                       + [(text["id"], "color", colour([1, 1, 1, 1] if hot else ink))]
                for state, hot in (("default", False), ("hover", True), ("focus", True), ("pressed", True), ("disabled", False))
            })
            command = {"event": event} if event else {"action": "campaignNew"}
            if ja and name == "start":
                doc.events["jkEnterJaden"] = [{"op": "action", "action": "campaignNew"}]
                command = {"event": "jkEnterJaden"}
            if rank is not None:
                command["detail"] = 7 + rank
            elif name in ("start", "back") and (ja or name == "start"):
                command["detail"] = 11 if name == "start" else 12
            return group(ident, rect(*box), children,
                         control={"role": "button", "label": key, "states": states, **command})

        # quit.menu opens with the negative choice focused. The four sibling
        # pages remain available, while the bottom row belongs to confirmation.
        quit_art = [
            ("main_centerblue", 156, 154, 320, 240), ("menu_side_text", 0, 0, 160, 480),
            ("menu_side_text_right", 480, 0, 160, 480), ("main_background", 0, 0, 640, 480),
            ("jediacademy", 107, 8, 428, 112), ("menu_boxes_left", 0, 50, 320, 160),
            ("menu_boxes_right", 320, 50, 320, 160),
        ] if ja else home
        quit_nodes = [image(title + "-quit-" + name, prefix + name, rect(*box), leaving) for name, *box in quit_art]
        quit_nodes.extend(navigation(title, "quit", leaving))
        bank = 91209500 if ja else 90069500
        bar = rect(*layers[-1][1:])
        quit_nodes.append(classic_menu.highlight(title + "-quit-bar", bar))
        for suffix, key, box, size, color in (
                ("title", bank, bar, 18, [.549, .854, 1, 1] if ja else [1, 1, 1, 1]),
                ("prompt", bank + 16, rect(0, 250, 640, 20) if ja else rect(150, 270, 450, 20),
                 24, [1, 1, 1, 1] if ja else [.433, .703, .722, 1])):
            quit_nodes.append(label(title + "-quit-" + suffix, "#str_" + str(key),
                                    {**box, **typeface("profont", size, 1.25 * size, color),
                                     "text-align": keyword("center"), "pointer-events": keyword("none")}))
        quit_nodes.append(button("no", "#str_" + str(bank + 5), (59 if ja else 245, 444, 130, 24),
                                 "jk-stay", visible=leaving))
        quit_nodes.append(button("yes", "#str_" + str(bank + 7), (454 if ja else 375, 444, 130, 24),
                                 "jk-confirmExit", visible=leaving))
        quit_frame = group(title + "-quit-frame", classic_menu.canvas(), quit_nodes)
        panels.append(group(title + "-quit", {**FULL, "display": keyword("none")}, [academy_ui.sky("jk3-quit-sky"), quit_frame] if ja else [quit_frame],
                            modal={"initialFocus": title + "-no", "back": "jk-stay"}))
        doc.bind(title + ".quit", title + "-quit", "display", _sel(leaving, "block", "none"))

        art_count = len(nodes)
        for rank, y in enumerate((196, 243, 289, 335) if ja else (200, 240, 280, 320)):
            box = (225, y, 190, 40) if ja else (250, y, 250, 40)
            nodes.append(button("rank" + str(rank), f"#str_{989938 + rank}", box, title + "Rank" + str(rank), rank))
        nodes.extend(navigation(title, "new", show))
        nodes.append(button("modifiers", "#str_989983", (160 if ja else 215, 384, 320, 27), "jk-modifiers"))
        nodes.append(button("back", "#str_230045", (59 if ja else 255, 444, 130, 24), "jk-home"))
        nodes.append(button("start", "#str_91208072" if ja else "#str_989943", (455 if ja else 435, 444, 130, 24), None))
        # The retained runtime requires visible modals to form a single chain.
        # Keep the title art behind the shared editor and hide the rank controls.
        controls = group(title + "-rank-controls", {**FULL, "display": keyword("block")}, nodes[art_count:],
                         modal={"initialFocus": title + "-rank1", "back": "jk-home"})
        doc.bind(title + ".ranks", controls["id"], "display", _sel(_s("jk.modifiers"), "none", "block"))
        frame = group(title + "-frame", classic_menu.canvas(),
                      [*nodes[:art_count], controls])
        if not ja:
            classic_menu.entrance(doc, frame, show, ("jkRankShow", "jk-newGame"))
            classic_menu.entrance(doc, quit_frame, leaving, ("jkQuitShow",))
        panels.append(group(title + "-new", {**FULL, "display": keyword("none")}, [frame]))
        doc.bind(title + ".visible", title + "-new", "display", _sel(show, "block", "none"))
    panels.extend(_creation(doc, rect, image, navigation))
    panels.append(_encounters(doc))
    doc.bind("jk.opened", "jk-campaign", "display", _sel(opened, "block", "none"))
    return group("jk-campaign", {**FULL, "display": keyword("none")}, panels)


def _steps(node, prop, keys, count, *, fixed=False):
    return {**track(node, prop, keys), "paintSteps": count, "fixedStart": fixed}


def _first_game(doc):
    # newgame_first.menu uses separate step intervals for the preview,
    # difficulty rows and frame halves. Returning from a sibling uses newgame.menu.
    def move(name, start, end, ms=500):
        # transition takes an explicit start on every open. Only transition2
        # (character and saber pages) inherits a partially painted rectangle.
        return [_steps("jk3-" + name, axis, [(0, length(a*1.5)), (ms, length(b*1.5))],
                       25, fixed=True)
                for axis, a, b in zip(("left", "top", "width", "height"), start, end) if a != b]

    # Scale the movie and mask together. Resizing the decoded image alone
    # leaves rectangular corners visible inside the collapsing reticle.
    preview = [track("jk3-videologo-window", "transform", [
        (0, transform()), (149.999, transform(-10, -1, .01, .01)), (150, transform())])]
    doc.timelines.add("jkCloseVideo", 150, preview, complete="jkPreviewDone")
    tracks = (academy_ui.close_tracks()
              + move("menu_boxes_left", (-320, 50), (0, 50), 50)
              + move("menu_boxes_right", (640, 50), (320, 50))
              + move("back", (-320, 444), (59, 444))
              + move("start", (834, 444), (455, 444)))
    for route, x, y, goal in (("newGame", 36, 212, 7), ("loadGame", 36, 310, 170),
                               ("controls", 456, 212, 340), ("settings", 456, 310, 502)):
        tracks.extend(move("new-" + route, (x, y), (goal, 126)))
    for i, (start, end) in enumerate(zip((526, 578, 629, 680), (196, 243, 289, 335))):
        tracks.extend(move("rank" + str(i), (225, start), (225, end), 375))
    # newgame_title and difficulty_background share the native paint clock.
    for node in ("jk3-menu_blendbox", "jk3-heading"):
        doc.bind(node + ".fade", node, "opacity", {"op": "*", "args": [_s("jk.titleStep"), .1]})
    doc.timelines.add("jkFirstGame", 500, tracks)


def _creation(doc, rect, image, navigation, *, arena=False):
    """ui/character.menu and ui/saber.menu before a player exists."""
    for name in ("family", "tab", "first", "hilt", "blade", "option", *[f"chosen{i}" for i in range(4)]):
        doc.state["jk." + name] = {"type": "number", "initial": 0}
    for name in ("body", "skin", "species", "hiltModel", "hiltName", "action",
                 *[f"part{i}" for i in range(4)], *[f"swatch{i}" for i in range(9)]):
        doc.state["jk." + name] = {"type": "string", "initial": ""}
    for i in range(3):
        doc.state[f"jk.tint{i}"] = {"type": "number", "initial": 1}
    doc.state["jk.scrollable"] = {"type": "boolean", "initial": False}
    doc.state["jk.thumb"] = {"type": "number", "initial": 47}
    doc.state["jk.ready"] = {"type": "boolean", "initial": False}
    route = "multiplayerPanel" if arena else "campaignNew"
    dispatch = {"play.command": "profile"} if arena else {}
    if not arena:
        doc.events["jkReturnRank"] = [{"op": "setState", "values": {"jk.stage": 0, "jk.rank": 1, "jk.titleStep": 10}}]
    doc.events["jkSaberEscape"] = [{"op": "setState", "values": {**dispatch, "jk.action": "escape"}},
                                   {"op": "action", "action": route}]
    tint = [_s(f"jk.tint{i}") for i in range(3)]
    gold = [1, .682, 0, 1]
    blue = [.549, .854, 1, 1]
    white = [1, 1, 1, 1]

    def text(name, key, box, color=blue, size=20, centered=False):
        if name in ("jaden-title", "weapon-title"):
            box = (box[0] + 5, box[1] - 1, *box[2:])
            size, centered = 14, True
        return label(name, key, {**rect(*box), **typeface("profont", size, 1.5 * box[3], color),
                                 "pointer-events": keyword("none"), "text-align": keyword("center" if centered else "left")})

    def button(name, key, box, action, option=0, *, field=None, icon=None, selected=None):
        if action:
            doc.events[name] = [{"op": "setState", "values": {**dispatch, "jk.action": action, "jk.option": option}},
                                {"op": "action", "action": route}]
        if name == "weapon-back":
            doc.events[name].append({"op": "if", "condition": _not(_s("motion_reduced")),
                                     "then": [{"op": "playTimeline", "timeline": "jaden-frame-enter"}]})
        if action in ("species", "hilt"):
            doc.events["onRightClick::" + name] = [
                {"op": "setState", "values": {**dispatch, "jk.action": action, "jk.option": -1}},
                {"op": "action", "action": route}]
        content = []
        props = rect(*box)
        if icon is not None:
            inset = rect(1, 1, box[2] - 2, box[3] - 2) if action in ("part", "tint") else FULL
            art = picture(name + "-icon", "", {**inset, "pointer-events": keyword("none")}, fit="fill")
            art["properties"]["opacity"] = number(1)
            if action in ("blade", "other"):
                art["properties"]["image-color"] = colour([.75, .75, .75, 1])
            if action == "tint":
                # PublishCreation supplies either a plain white swatch or a
                # material with its own tint stages. Keep the empty slot hidden.
                plain = _eq(icon, "q4-decl/_white")
                fill = group(name + "-white", {**inset, "pointer-events": keyword("none"),
                                              "background-color": colour(white), "display": keyword("none"),
                                              "opacity": number(1)})
                doc.bind(name + ".fill", fill["id"], "display", _sel(plain, "block", "none"))
                content.append(fill)
                art["properties"]["display"] = keyword("block")
                doc.bind(name + ".material", art["id"], "display", _sel(plain, "none", "block"))
                source = _sel(plain, "", icon)
            else:
                source = icon
            doc.bind(name + ".image", art["id"], "image", source)
            if action == "part":
                art["properties"]["image-color"] = colour(white)
                doc.bind(name + ".tint", art["id"], "image-color", [*tint, 1])
            if not isinstance(icon, str):
                props["display"] = keyword("none")
                doc.bind(name + ".visible", name, "display", _sel(_eq(icon, ""), "none", "block"))
            content.append(art)
        else:
            if action == "hilt":
                caption = text(name + "-text", key, (30, 2, 160, 16), [.65, .65, 1, 1])
            elif action == "type":
                caption = text(name + "-text", key, (0, 0, 168, 16), gold, 17)
                caption["properties"]["white-space"] = keyword("nowrap")
            elif action in ("tab", "species"):
                ink = gold if action == "tab" else [.615, .615, .956, 1]
                caption = text(name + "-text", key, (0, -5, *box[2:]), ink, 18)
            else:
                caption = text(name + "-text", key, (0, -1, *box[2:]), gold,
                               20 if action in ("next", "begin") else 22, centered=True)
            if field:
                doc.bind(name + ".label", caption["id"], "text", _s("jk." + field))
            content.append(caption)
        if action == "tab":
            doc.bind(name + ".selected", caption["id"], "color", [_sel(selected, a, b) for a, b in zip(white, gold)])
        elif selected is not None:
            mark = group(name + "-mark", {**rect(0, 0, box[2] - 1, box[3] - 1),
                                         "pointer-events": keyword("none"), "display": keyword("none"),
                                         "border-color": colour([.66, .66, 1, 1]), "border-width": length(1.5),
                                         "box-sizing": keyword("border-box")}, [])
            doc.bind(name + ".mark", mark["id"], "display", _sel(selected, "block", "none"))
            content.append(mark)
        # saber.menu uses a dimmed image and a frame on hover, without
        # the text buttons' glow or a persistent list selection rectangle.
        changes = {}
        for state in ("default", "hover", "focus", "pressed", "disabled"):
            hot = state in ("hover", "focus", "pressed")
            if action in ("blade", "other"):
                changes[state] = [(art["id"], "image-color", colour(white if hot else [.75, .75, .75, 1])),
                                  (name + "-rim", "border-color", colour([.66, .66, 1, 1] if hot else [.33, .33, .5, 1]))]
            elif icon is None:
                changes[state] = [(name + "-glow", "opacity", number(1 if hot else 0))]
            else:
                changes[state] = [(art["id"], "opacity", number(.5 if state == "disabled" else 1))]
                if action == "tint":
                    changes[state].append((fill["id"], "opacity", number(.5 if state == "disabled" else 1)))
        if action in ("blade", "other"):
            content.append(group(name + "-rim", {**FULL, "pointer-events": keyword("none"),
                                 "border-color": colour([.33, .33, .5, 1]),
                                 "border-width": length(1.5), "box-sizing": keyword("border-box")}, []))
        elif icon is None:
            content.insert(0, picture(name + "-glow", "q4-decl/jk3/controls/menu_buttonback",
                                      {**FULL, "opacity": number(0), "pointer-events": keyword("none")}, fit="fill"))
        states = doc.states(name, changes)
        subject = {"type": 15 + option, "other": 18, "species": 7, "tint": 8, "tab": 9 + option, "part": 14, "scroll": 14,
                   None: 12, "next": 13, "hilt": 7, "blade": 8, "back": 9, "begin": 10}[action]
        return group(name, props, content, control={"role": "button", "label": key, "states": states,
                                                           "detail": subject,
                                                           "event": name if action else "jk-back"})

    def page(name, stage, art, children, focus, back):
        opened = _eq(_s("play.page"), 7) if arena else _and(_s("jk.open"), _s("jk.academy"))
        show = _and(opened, _eq(_s("jk.stage"), stage))
        directory = "hud/player/" if stage == 1 else "saber_menu/"
        nodes = []
        for i, (material, *box) in enumerate(art):
            if material in ("charmenu_bottom", "main_centerblue"):
                continue
            ident = f"{name}-art{i}"
            nodes.append(academy_ui.editor_art(ident, material, box) or
                         image(ident, "q4-decl/jk3/" + directory + material, rect(*box), show))
        nodes.extend(navigation("jk3", name, show))
        frame = group(name + "-frame", classic_menu.canvas(), nodes + children)
        if stage == 2:
            events = ("jaden-next",)
        elif arena:
            events = ("roster-custom-1",)
        else:
            events = ("jkEnterJaden", "jkSaberEscape")
        classic_menu.entrance(doc, frame, _s("play.academy" if arena else "jk.academy"), events)
        doc.bind(name + ".visible", name, "display", _sel(show, "block", "none"))
        return group(name, {**FULL, "display": keyword("none"), "background-color": colour([0, 0, 0, 1])},
                     [academy_ui.sky(name + "-sky"), frame], modal={"initialFocus": focus, "back": back})

    lights = [{"origin": [-64, -48, 48], "colour": [.85, .85, .85]},
              {"origin": [-40, 72, 80], "colour": [.65, .65, .65]}]
    boxes = [("menu_boxes_left", 0, -60, 320, 160), ("menu_boxes_right", 320, -60, 320, 160)]
    # Keep character.menu's animated rectangles in canvas coordinates, but
    # clip the enlarged body to the portrait so it cannot cover Next or Back.
    portrait = (365, 76, 268, 346)
    def local_box(x, y, w, h):
        return x - portrait[0], y - portrait[1], w, h

    full_body = local_box(355, 84, 300, 340)
    body = {"id": "jaden-body", "type": "model", "properties": {**rect(*full_body),
                                                               "pointer-events": keyword("none")},
            "scene": {"parts": [{"model": _s("jk.body"), "skin": _s("jk.skin"), "anim": "BOTH_WALK1",
                                 "animClass": _s("jk.body")}], "tint": tint, "rotationSpeed": 50, "fov": 50, "rotation": [0, 180, 0],
                      "origin": [0, 0, -10], "camera": [-20 / .268, 0, 0], "lights": lights}}
    preview = group("jaden-portrait", {**rect(*portrait), "overflow": keyword("hidden"),
                                      "pointer-events": keyword("none")}, [body])
    character = [preview, text("jaden-title", "#str_91208059", (100, 54, 440, 16)),
                 text("jaden-family", "#str_91208041", (30, 88, 140, 24)),
                 button("jaden-species", "#str_91208041", (176, 92, 150, 16), "species", field="species"),
                 text("jaden-color", "#str_91208043", (30, 144, 160, 24)),
                 text("jaden-appearance", "#str_91208044", (30, 252, 180, 24))]
    for ident, y, height in (("tints", 168, 48), ("parts", 306, 93)):
        character.append(group("jaden-" + ident, {**rect(30, y, 292, height), "pointer-events": keyword("none"),
                               "box-sizing": keyword("border-box"), "background-color": colour([.66, .66, 1, .25]),
                               "border-color": colour([.66, .66, 1, 1]), "border-width": length(1.5)}, []))
    for i in range(9):
        character.append(button(f"jaden-tint{i}", "#str_91208043", (31 + 32*i, 169, 32, 32), "tint", i,
                                icon=_s(f"jk.swatch{i}"), selected=_eq(_s("jk.chosen3"), i)))
    for i, x in enumerate((30, 126, 224)):
        character.append(button(f"jaden-tab{i}", f"#str_{91208045 + i*2}", (x, 280, 90, 16), "tab", i,
                                selected=_eq(_s("jk.tab"), i)))
    # character.menu transition2 starts at the current interpolated rectangle,
    # so a second click during a zoom reverses it without a jump.
    for name, target in (("jkHead", local_box(52, 84, 900, 1000)), ("jkBody", full_body)):
        doc.timelines.add(name, 500, [_steps("jaden-body", axis, [(0, length(a*1.5)), (500, length(b*1.5))], 25)
                                      for axis, a, b in zip(("left", "top", "width", "height"), full_body, target) if axis != "top"])
    for i in range(3):
        doc.events[f"jaden-tab{i}"].append({"op": "playTimeline", "timeline": "jkBody" if i else "jkHead"})
    for event in (("jk-back", "play.multiplayerSetup") if arena else ("jkReturnRank", "jkHide")):
        doc.events[event].append({"op": "playTimeline", "timeline": "jkBody"})
    doc.events["onDeactivate"].append({"op": "playTimeline", "timeline": "jkBody"})
    current = _sel(_eq(_s("jk.tab"), 0), _s("jk.chosen0"),
                   _sel(_eq(_s("jk.tab"), 1), _s("jk.chosen1"), _s("jk.chosen2")))
    for i in range(4):
        character.append(button(f"jaden-part{i}", "#str_91208044", (31 + i*72, 307, 72, 72), "part", i,
                                icon=_s(f"jk.part{i}"), selected=_eq(current, {"op": "+", "args": [_s("jk.first"), i]})))
    scroll = []
    for ident, material, x, width in (("track", "scrollbar", 46, 261), ("thumb", "scrollbar_thumb", 47, 16)):
        scroll.append(picture("jaden-" + ident, "q4-decl/jk3/controls/" + material,
                              {**rect(x, 382, width, 16), "pointer-events": keyword("none")}, fit="fill"))
    doc.bind("jaden-thumb.left", "jaden-thumb", "left", {"op": "*", "args": [_s("jk.thumb"), 1.5]})
    for side, x, delta in (("left", 31, -1), ("right", 305, 1)):
        scroll.append(button("jaden-" + side, "#str_91208044", (x, 382, 16, 16), "scroll", delta,
                             icon=f"q4-decl/jk3/player_setup/scrollbar_arrow_{side}"))
    for part in scroll:
        part["properties"]["display"] = keyword("none")
        doc.bind(part["id"] + ".scrollable", part["id"], "display", _sel(_s("jk.scrollable"), "block", "none"))
    character.extend(scroll)
    character.extend([button("jaden-back", "#str_91208051", (59, 444, 130, 24), None),
                      button("jaden-next", "#str_91208028" if arena else "#str_91208072", (455, 444, 130, 24), "next")])
    creation = page("jaden", 1, [("main_centerblue", 156, 154, 320, 240), ("menu_side_text", 0, 0, 160, 480),
                                ("menu_side_text_right", 480, 0, 160, 480), ("charmenu", 0, 0, 640, 480),
                                *boxes, ("menu_blendbox", 100, 54, 440, 16), ("charmenu_bottom", 320, 360, 320, 120)],
                    character, "jaden-species", "jk-back")
    hilt = {"id": "weapon-hilt", "type": "model", "properties": {**rect(12, 240, 615, 170),
                                                              "pointer-events": keyword("none")},
            "scene": {"parts": [{"model": _s("jk.hiltModel")}], "preview": "campaign-hilt",
                      "previewIndex": _s("jk.blade"), "previewCount": 5,
                      "camera": [-32, 0, 0], "lights": lights, "fov": 50}}
    if arena:
        # player2.menu keeps the same model crop and body tabs. saber.menu
        # adds two independent hilt lists, a second palette and red blades.
        hilt["properties"].update(rect(12, 120, 615, 295))
        del hilt["scene"]["previewIndex"], hilt["scene"]["previewCount"]
        hilt["scene"]["preview"] = "arena-hilt"
        doc.state["jk.category"] = {"type": "number", "initial": 2}
        dual = _eq(_s("jk.category"), 4)
        saber = [hilt, text("weapon-title", "#str_91200500", (100, 54, 440, 16)),
                 text("weapon-type", "#str_91200501", (32, 96, 160, 24)),
                 button("weapon-apply", "#str_91208028", (455, 444, 130, 24), "begin")]
        for i, category in enumerate((2, 4, 5)):
            control = button(f"weapon-mode{i}", f"#str_{91200502+i}", (32, 132+i*20, 160, 16), "type", i)
            control["children"][0]["properties"].update(rect(0, 0, 180, 16))
            node = control["children"][-1]
            node["properties"]["text-align"] = keyword("left")
            doc.bind(node["id"]+".color", node["id"], "color",
                     [_sel(_eq(_s("jk.category"), category), 1, n) for n in (.65, .65, 1, 1)])
            saber.append(control)
            doc.events[f"weapon-mode{i}"].append({"op": "playTimeline",
                                                 "timeline": "jkBladeWide" if i else "jkBladeNarrow"})
        for hand in (1, 2):
            name = f"weapon-hand{hand}"
            selected = f"jk.selected{hand}"
            doc.state[selected] = {"type": "number", "initial": -1}
            nodes = [text(name+"-title", f"#str_{91200504+hand}", (240, 80 if hand == 1 else 150, 160, 16), blue, 16),
                     text(name+"-color", f"#str_{91200506+hand}", (446, 96 if hand == 1 else 152, 165, 16), blue, 17)]
            entries = []
            for i in range(10):
                tag = name+f"-row{i}"
                token = f"jk.hilt{hand}_{i}"
                doc.state[token] = {"type": "string", "initial": ""}
                label_node = text(tag+"-text", "#str_91200505", (2, 0, 140, 16), [.615, .615, .956, 1], 17)
                doc.bind(tag+".name", label_node["id"], "text", _s(token))
                doc.bind(tag+".live", tag, "display", _sel(_eq(_s(token), ""), "none", "block"))
                doc.bind(tag+".selected", tag, "background-color", [.5, .5, .5, _sel(_eq(_s(selected), i), .5, 0)])
                doc.events[tag] = [{"op": "setState", "values": {**dispatch, "jk.action": "right" if hand == 1 else "left",
                                                                  "jk.option": i}}, {"op": "action", "action": route}]
                states = doc.states(tag, {mode: [(label_node["id"], "color", colour(white if hot else [.615,.615,.956,1]))]
                                          for mode, hot in (("default", False), ("hover", True), ("focus", True),
                                                            ("pressed", True), ("disabled", False))})
                entries.append(group(tag, {"position": keyword("relative"), "height": length(24), "width": length(210),
                                           "display": keyword("none"), "flex-shrink": number(0),
                                           "background-color": colour([0,0,0,0])}, [label_node],
                                     control={"role":"button", "label":"#str_91200505", "states": states,
                                              "event":tag, "detail":6+hand}))
            column = group(name+"-rows", {"position": keyword("relative"), "display": keyword("flex"),
                                         "flex-direction": keyword("column")}, entries)
            y = 95 if hand == 1 else 165
            nodes.append(group(name+"-hilts", {**rect(240, y, 160, 54), "overflow": keyword("auto"),
                "box-sizing": keyword("border-box"), "border-width": length(1.5),
                "border-color": colour([0, 0, .8, 1]), "background-color": colour([0, 0, .5, .25])}, [column]))
            # Item_ListBox_Paint reserves one 16-unit column for the line buttons.
            # Both feeders keep independent wheel, thumb and keyboard capture.
            rail = name+"-scroll"
            def piece(part, leaf, props):
                return image(rail+part, "q4-decl/jk3/saber_menu/scrollbar"+leaf,
                             {**props, "pointer-events": keyword("none")},
                             _and(_eq(_s("play.page"), 7), _eq(_s("jk.stage"), 2)))
            thumb = group(rail+"-thumb", {**rect(0, 0, 16, 16), "opacity": number(1)},
                          [piece("-grip", "_thumb", dict(FULL))])
            channel = group(rail+"-track", rect(0, 16, 16, 20), [piece("-rail", "", dict(FULL)), thumb])
            states = doc.states(rail, {state: [(rail+"-thumb", "opacity", number(.5 if state == "disabled" else 1))]
                                       for state in ("default", "hover", "focus", "pressed", "disabled")})
            nodes.append(group(rail, rect(383, y+1, 16, 52), [
                piece("-up", "_arrow_up_a", rect(0, 0, 16, 16)), channel,
                piece("-down", "_arrow_dwn_a", absolute(left=0, bottom=0, width=24, height=24))],
                control={"role": "scrollbar", "label": f"#str_{91200504+hand}", "viewport": name+"-hilts",
                         "lineStep": 24, "lineButtons": True, "minimumThumb": 24,
                         "parts": {"track": rail+"-track", "thumb": rail+"-thumb"}, "states": states}))
            if hand == 1:
                doc.bind(name+".height", name+"-hilts", "height", _sel(dual, 81, 180))
                doc.bind(rail+".height", rail, "height", _sel(dual, 78, 177))
                doc.bind(rail+".span", rail+"-track", "height", _sel(dual, 30, 129))
            for i, color in enumerate(("blue", "green", "orange", "purple", "yellow", "red")):
                nodes.append(button(name+"-"+color, "#str_91200507", (446+i*27, 124 if hand == 1 else 170, 24, 24),
                                    "blade" if hand == 1 else "other", i, icon="q4-decl/jk3/saber_menu/saber_icon_"+color))
            # A full-canvas group here consumes pointer hits on the type
            # buttons and the other hand. Gate the second hand at its actual bounds.
            if hand == 2:
                for part in nodes:
                    part["properties"]["display"] = keyword("none")
                    doc.bind(part["id"] + ".dual", part["id"], "display", _sel(dual, "block", "none"))
            saber.extend(nodes)
        art = [("sabermenu_back", 0, 0, 640, 480), ("sabermenu_box", 4, 66, 219, 165)]
        # jamp/saber.menu hides box2. UI_SetSaberBoxesandHilts opens box3
        # expanded even for single. Only a type selection contracts it.
        art.extend([("sabermenu_box_top", 418, 66, 219, 60),
                    ("sabermenu_box_middle", 418, 126, 219, 44),
                    ("sabermenu_box_bottom", 418, 170, 219, 60)])
        for timeline, height in (("jkBladeNarrow", 0), ("jkBladeWide", 44)):
            doc.timelines.add(timeline, 100, [
                _steps("weapon-art3", "height", [(0, length(66)), (100, length(height * 1.5))], 5),
                _steps("weapon-art4", "top", [(0, length(255)), (100, length((126 + height) * 1.5))], 5)])
        for event in ("weapon-apply", "jkSaberEscape", "play.multiplayerSetup", "onDeactivate"):
            doc.events[event].extend({"op": "cancelTimeline", "timeline": name, "policy": "base"}
                                     for name in ("jkBladeNarrow", "jkBladeWide"))
        return [creation, page("weapon", 2, [*art, *boxes, ("menu_blendbox", 100, 54, 440, 16)], saber,
                               "weapon-mode0", "jkSaberEscape")]

    saber = [hilt, text("weapon-title", "#str_91200500", (100, 50, 440, 16)),
             text("weapon-type", "#str_91200501", (32, 96, 160, 24)),
             text("weapon-standard", "#str_91200502", (32, 132, 160, 16), white),
             text("weapon-hilts", "#str_91200531", (240, 96, 160, 24)),
             button("weapon-cycle", "#str_91200505", (210, 130, 210, 20), "hilt", field="hiltName"),
             text("weapon-tint", "#str_91200507", (446, 96, 160, 24)),
             text("weapon-style", "#str_91200533", (175, 190, 225, 24), [.65, .65, 1, 1]),
             text("weapon-medium", "#str_91200535", (400, 190, 160, 24), [.65, .65, 1, 1]),
             button("weapon-back", "#str_91200540", (59, 444, 130, 24), "back"),
             button("weapon-begin", "#str_91210913", (428, 444, 167, 24), "begin")]
    for i, color in enumerate(("blue", "green", "orange", "purple", "yellow")):
        saber.append(button("weapon-" + color, "#str_91200507", (446 + i*34, 124, 24, 24), "blade", i,
                            icon="q4-decl/jk3/saber_menu/saber_icon_" + color))
    art = [("sabermenu_back", 0, 0, 640, 480), ("sabermenu_box", 4, 66, 219, 165)]
    for x in (212, 418):
        art.extend([("sabermenu_box_top", x, 66, 219, 60), ("sabermenu_box_bottom", x, 126, 219, 60)])
    art.extend([("sabermenu_stylebox_left", 227, 183, 198, 40),
                ("sabermenu_stylebox_right", 425, 183, 198, 40)])
    return [creation, page("weapon", 2, [*art, *boxes, ("menu_blendbox", 100, 50, 440, 16)], saber,
                           "weapon-cycle", "jkSaberEscape")]



def load_browser(doc, rows, chosen, root):
    """Retail loadgame.menu layouts over the session's guarded save window."""
    doc.state["jk.hint"] = {"type": "number", "initial": -1}
    doc.detail = {"state": "jk.hint", "none": -1, "pointerRegion": {"node": "jk-feeder", "value": 9}}
    doc.state["jk.map"] = {"type": "string", "initial": ""}
    doc.state["jk.comment"] = {"type": "string", "initial": ""}

    _logo_state(doc)
    doc.state["jk.load"] = {"type": "number", "initial": 0}
    doc.state["jk.route"] = {"type": "string", "initial": ""}
    doc.session("campaignMenu", "campaignMenu")
    doc.state["jk.resume"] = {"type": "number", "initial": -1}
    doc.session("checkpoint", "loadSave")
    doc.actions["checkpoint"]["arguments"].update(index=_s("jk.resume"), generation=_s("browser.generation"))
    ja = _eq(_s("jk.load"), 3)
    active = _not(_eq(_s("jk.load"), 0))

    def rect(x, y, w, h):
        return absolute(left=x * 1.5, top=y * 1.5, width=w * 1.5, height=h * 1.5)

    visibility = set()

    def shown(name, condition):
        visibility.add(name)
        doc.bind(name + ".shown", name, "display", _sel(condition, "block", "none"))

    def caption(name, key, props, ink, size=19):
        return label(name, key, {**props, **typeface("profont", size, 24, ink),
                                 "white-space": keyword("nowrap"), "overflow": keyword("hidden"),
                                 "text-align": keyword("center"), "pointer-events": keyword("none")})

    for name in ("load-stage", "load-backing"):
        shown(name, _not(active))
    parts = []
    for academy in (False, True):
        title = "jk3" if academy else "jk2"
        prefix = title + "-load-"
        visible = _and(active, ja if academy else _not(ja))
        ink = [1, .682, 0, 1] if academy else [.65, .65, 1, 1]

        def art(name, material, box):
            node = picture(prefix + name, "", {**box, "pointer-events": keyword("none")}, fit="fill")
            doc.bind(node["id"] + ".art", node["id"], "image",
                     _sel(visible, "q4-decl/" + title + "/controls/" + material, ""))
            return node

        layers = _campaign_layers(academy)
        nodes = []
        for name, *box in layers:
            if name in ("menu1", "main_background", "menu_boxes_left", "menu_boxes_right", "main_centerblue"):
                continue
            if name == "menu3":
                nodes.append(classic_menu.outcast_beam(prefix + name, box, False))
                continue
            if name == "menu2b":
                nodes.append(_emblem(doc, "jk2-load-emblem", visible, rect(-122, 49, 398, 398)))
            node = art(name, name, rect(*box))
            if name in ("menu2", "menu2b"):
                glow = .5 if name == "menu2" else .25
                node["properties"]["image-color"] = colour([glow, glow, glow, 1])
            nodes.append(node)
        if academy:
            nodes.append(academy_ui.header(prefix + "rail"))
        load = "#str_91210002" if academy else "#str_90070000"
        white = [1, 1, 1, 1]
        if not academy:
            desc = caption(prefix + "desc", "#str_90070001", rect(150, 161, 106, 16), white, 16)
            comment = caption(prefix + "comment", "#str_200001", rect(256, 161, 344, 16), white, 16)
            for item in (desc, comment):
                item["properties"]["text-align"] = keyword("left")
            doc.bind(prefix + "comment.text", comment["id"], "text", _s("jk.comment"))
            nodes.extend([desc, comment])
        title_box = (105, 163, 440, 16) if academy else (150, 143, 450, 16)
        nodes.append(caption(prefix + "title", load, rect(*title_box), [.549, .854, 1, 1] if academy else white, 14))

        def button(route, key, x, y, w=130, h=24):
            name = prefix + route
            guarded = route in ("save", "delete", "checkpoint")
            glow = art(route + "-glow", "menu_blendbox2" if guarded else "menu_buttonback", {**FULL, "opacity": number(0)})
            text = caption(name + "-label", key, rect(0, 1, min(w, 180), 16) if guarded else
                           {**FULL, "margin-top": length((h * 1.5 - 24) / 2)}, ink, 13 if route == "checkpoint" else 16 if guarded else 19)
            if guarded:
                text["properties"]["text-align"] = keyword("right")
            states = doc.states(name, {
                state: [(glow["id"], "opacity", number(1 if hot else 0)),
                        (text["id"], "color", colour([1, 1, 1, 1] if hot else ink[:3] + [.35 if state == "disabled" else 1]))]
                for state, hot in (("default", False), ("hover", True), ("focus", True), ("pressed", True), ("disabled", False))
            })
            # descText is shared by pointer hover and keyboard focus.
            pause = 91209400 if academy else 90069400
            hints = {"newGame": 91210901 if academy else 90070901, "controls": pause + 5,
                     "settings": pause + 7, "exit": pause + 9, "save": 91210003 if academy else 90070002,
                     "delete": 91210005 if academy else 90070004, "checkpoint": 91210007 if academy else 90070006,
                     "back": 91210001}
            detail = list(hints).index(route)
            hint = caption(name + "-hint", "#str_" + str(hints[route]),
                           rect(10, 416, 620, 22) if academy else rect(125, 415, 500, 22),
                           [1, .682, 0, .8] if academy else [.235, .882, .847, 1], 18 if academy else 15)
            nodes.append(hint)
            shown(hint["id"], _and(_eq(_s("jk.hint"), detail), _eq(_s("load.error"), "")))
            control = {"role": "button", "label": key, "states": states, "detail": detail}
            if guarded:
                control["context"] = _s("browser.context" if route == "checkpoint" else "load.context")
                available = {"op": ">=", "args": [_s("jk.resume"), 0]} if route == "checkpoint" else chosen
                doc.bind(name + ".enabled", name, "enabled", available)
            if route in ("controls", "settings", "exit"):
                control["event"] = name
                doc.events[name] = [{"op": "setState", "values": {"jk.route": route}},
                                    {"op": "action", "action": "campaignMenu"}]
            elif route == "delete":
                control["event"] = "deleteRequested"
            else:
                control["action"] = route
            nodes.append(group(name, rect(x, y, w, h), [glow, text], control=control))

        x = (7, 170, 340, 502) if academy else (115, 245, 375, 505)
        y = 126 if academy else 115
        button("newGame", "#str_91210900" if academy else "#str_90070900", x[0], y)
        nodes.append(art("current", "menu_buttonback", rect(x[1], y, 130, 24)))
        nodes.append(caption(prefix + "load", "#str_91209402" if academy else "#str_90069402",
                             rect(x[1], y + 4, 130, 16), [1, 1, 1, 1]))
        button("controls", "#str_91209404" if academy else "#str_90069404", x[2], y)
        button("settings", "#str_91209406" if academy else "#str_90069406", x[3], y)
        button("exit", "#str_91209408" if academy else "#str_90069408", 255 if academy else 115, 444)
        if academy:
            button("back", "#str_91210000", 59, 444)
        button("save", load, 440, 360 if academy else 350, 190 if academy else 175, 20 if academy else 25)
        button("delete", "#str_91210004" if academy else "#str_90070003", 440, 385 if academy else 375, 175, 25)
        button("checkpoint", "#str_91210006" if academy else "#str_90070005", 435, 410 if academy else 400, 180, 25)
        name = prefix + "art"
        parts.append(group(name, FULL, nodes))
        shown(name, visible)

    # Item_SetScreenCoords adds borderSize before the ownerdraw and
    # feeder receive their rectangles. Width and height stay unchanged.
    border = 1
    top = _sel(ja, (200 + border) * 1.5, (190 + border) * 1.5)
    shot = picture("jk-shot", "", rect(435 + border, 190 + border, 180, 135), fit="fill")
    doc.bind("jk-shot.image", "jk-shot", "image", _sel(_and(active, chosen), _s("load.shot"), ""))
    doc.bind("jk-shot.top", "jk-shot", "top", top)
    parts.append(shot)
    # UI_ALLMAPS_SELECTION paints the stored map name immediately below
    # the levelshot, independently of the player's editable save comment.
    map_name = caption("jk-shot-map", "#str_200001", rect(435 + border, 325 + border, 180, 20), [1, 1, 1, 1], 16)
    map_name["properties"]["text-align"] = keyword("left")
    doc.bind("jk-shot-map.text", "jk-shot-map", "text", _sel(chosen, _s("jk.map"), ""))
    doc.bind("jk-shot-map.top", "jk-shot-map", "top", {"op": "+", "args": [top, 135 * 1.5]})
    doc.bind("jk-shot-map.color", "jk-shot-map", "color", [_sel(ja, c, 1) for c in (.549, .854, 1)] + [1])
    parts.append(map_name)
    for ident, x, y, w, h, outcast, academy in (
            ("picture", 435, 190, 180, 135, [.265, .824, .886, .25], [0, 0, .8, 1]),
            ("list", 145, 190, 285, 230, [.5, .5, .5, .5], [0, 0, .8, 1])):
        name = "jk-load-border-" + ident
        frame = group(name, {**rect(x + border, y + border, w, h), "border-width": length(1.5), "border-color": colour(outcast),
                             "box-sizing": keyword("border-box"), "pointer-events": keyword("none")}, [])
        tint = [_sel(ja, a, b) for a, b in zip(academy, outcast)]
        doc.bind(name + ".top", name, "top", top)
        if ident == "list":
            tint = [_sel(_eq(_s("jk.hint"), 9), _sel(ja, 1, hot), cold)
                    for hot, cold in zip((.265, .824, .886, 1), tint)]
            for prop, a, b in (("left", 40 + border, x + border), ("width", 360, w), ("height", 190, h)):
                doc.bind(name + "." + prop, name, prop, _sel(ja, a * 1.5, b * 1.5))
        doc.bind(name + ".tint", name, "border-color", tint)
        parts.append(frame)
    cells = []
    for i in range(rows):
        ident = "jk-slot-" + str(i)
        field = "load.row" + str(i)
        slot = {"op": "+", "args": [_s("load.first"), i]}
        selected = _eq(_s("load.selected"), slot)
        shown(ident, {"op": "<", "args": [slot, _s("load.count")]})
        doc.state[f"jk.stamp{i}"] = {"type": "string", "initial": ""}
        # FEEDER_SAVEGAMES accepts the selected row on Enter. Pointer users
        # first select it, then repeat within the list box double-click time.
        doc.events[f"jkFocus{i}"] = [{"op": "focus", "control": ident}]
        doc.events["onFirstClick::" + ident] = [
            {"op": "setState", "values": {"load.pick": i}}, {"op": "action", "action": "select"}]
        bar = group(ident + "-bar", {**FULL, "background-color": colour([.5, .5, .5, .5])})
        shown(bar["id"], selected)
        children = [bar]
        for prop, left, width in (("name", 7, 150), ("stamp", 160, 108)):
            label_id = ident + "-" + prop
            children.append(caption(label_id, "#str_200001", {**rect(left, 0, width, 16)},
                                    [.65, .65, 1, 1], 14))
            children[-1]["properties"]["text-align"] = keyword("left")
            doc.bind(label_id + ".color", label_id, "color",
                     [_sel(selected, 1, _sel(ja, a, b)) for a, b in ((.615, .65), (.615, .65), (.956, 1))] + [1])
            if prop == "stamp":
                doc.bind(label_id + ".width", label_id, "width", _sel(ja, 274.5, 162))
            doc.bind(label_id + ".text", label_id, "text", _s(f"jk.stamp{i}" if prop == "stamp" else field + ".name"))
        states = doc.states(ident, {
            state: [(ident, "background-color", colour([.34, .41, .67, .45 if hot else 0]))]
            for state, hot in (("default", False), ("hover", True), ("focus", True), ("pressed", True), ("disabled", False))
        })
        cells.append(group(ident, {"position": keyword("relative"), "background-color": colour([0, 0, 0, 0]), "height": length(24), "width": length(100, "%"),
                                   "flex-shrink": number(0)},
                           children, control={"role": "button", "label": "#str_200001", "event": "loadRow" + str(i),
                                              "context": _s(field + ".context"), "states": states}))
    cells.append(caption("jk-no-saves", "#str_231100", rect(0, 8, 266, 16), [1, 1, 1, 1]))
    shown("jk-no-saves", _eq(_s("load.count"), 0))
    viewport = group("jk-list", {**absolute(left=0, top=0, right=24, bottom=0), "overflow": keyword("auto"),
                                 "background-color": colour([0, 0, .5, .25])}, cells)
    # The original menu dedicates the ends to line arrows. Keep native
    # wheel, page, capture and keyboard handling on the same scrollbar.
    scroll = classic_scrollbar(doc, "jk-scroll", "jk-list", "#str_200001", active, ja,
                               absolute(right=1.5, top=1.5, width=24, bottom=1.5))
    parts.append(group("jk-feeder", rect(145 + border, 190 + border, 285, 230), [viewport, scroll]))
    doc.bind("jk-feeder.top", "jk-feeder", "top", top)
    for prop, a, b in (("left", 40 + border, 145 + border), ("width", 360, 285), ("height", 190, 230)):
        doc.bind("jk-feeder." + prop, "jk-feeder", prop, _sel(ja, a * 1.5, b * 1.5))
    for action, key, x, condition in (
            ("newer", "#str_231425", 405, {"op": ">", "args": [_s("load.first"), 0]}),
            ("older", "#str_231426", 510, {"op": "<", "args": [{"op": "+", "args": [_s("load.first"), rows]}, _s("load.count")]})):
        name = "jk-" + action
        edge = "onPageUp" if action == "newer" else "onPageDown"
        doc.events[edge + "::jk-list"] = [{"op": "if", "condition": _and(active, condition),
                                         "then": [{"op": "action", "action": action}]}]
        parts.append(group(name, {**rect(x, 444, 103, 24), "opacity": number(.7)}, [
            caption(name + "-label", key, FULL, [1, 1, 1, 1])], control={"role": "button", "label": key, "action": action,
                   "states": doc.states(name, {s: [(name, "opacity", number(.7 if s == "default" else 1))]
                                                 for s in ("default", "hover", "focus", "pressed", "disabled")})}))
        shown(name, condition)
    parts.append(caption("jk-load-error", "#str_200001", rect(110, 423, 300, 19), [1, .75, .5, 1], 16))
    doc.bind("jk-load-error.text", "jk-load-error", "text", _s("load.error"))
    doc.events["jkFocusBack"] = [{"op": "if", "condition": ja, "then": [{"op": "focus", "control": "jk3-load-back"}],
                                   "else": [{"op": "focus", "control": "jk2-load-newGame"}]}]
    for event, slot in (("onActivate", 0), ("pagedOlder", 0), ("pagedNewer", rows - 1)):
        doc.events[event].append({"op": "if", "condition": active, "then": [
            {"op": "if", "condition": ja, "then": [{"op": "focus", "control": "jk3-load-back"}],
             "else": [{"op": "focus", "control": "jk2-load-newGame"}]},
            {"op": "if", "condition": {"op": ">", "args": [_s("load.count"), 0]},
             "then": [{"op": "focus", "control": "jk-slot-" + str(slot)}]}]})
    def declare_visibility(node):
        if node["id"] in visibility:
            node["properties"] = {"display": keyword("block"), **node["properties"]}
        for child in node.get("children", ()):
            declare_visibility(child)

    declare_visibility(root)
    for part in parts:
        declare_visibility(part)
    shown("jk-load-panel", active)
    frame = group("jk-load-frame", classic_menu.canvas(), parts)
    skies = []
    for name, condition, background in (("jk-load-frame-sky", ja, academy_ui.sky),
                                        ("jk2-load-sky", _not(ja), classic_menu.outcast_sky)):
        sky = background(name)
        sky["properties"]["display"] = keyword("none")
        shown(name, _and(active, condition))
        skies.append(sky)
    classic_menu.entrance(doc, frame, active)
    return group("jk-load-panel", {**FULL, "display": keyword("none"), "background-color": colour([0, 0, 0, 1])},
                 [*skies, frame])


def video_warning(doc, live, can_apply, setup=False):
    """vid_warning.menu defers navigation while display edits are pending."""
    hint_state = "summary.section" if setup else "jk.warningHint"
    if not setup:
        doc.state[hint_state] = {"type": "number", "initial": -1}
        doc.detail = {"state": hint_state, "none": -1}
    pages = []
    for title, arena in ((2, False), (3, False), (2, True), (3, True)):
        if arena and not setup:
            continue
        ja = title == 3
        name = f"jk{title}-warning" + ("-arena" if arena else "")
        visible = _and(live, _eq(_s("jk.setup"), title))
        if setup:
            visible = _and(visible, _s("jk.arena") if arena else _not(_s("jk.arena")))
        white = [1, 1, 1, 1]
        yellow = [.96, .933, .40, 1]

        def rect(x, y, w, h):
            return absolute(left=x * 1.5, top=y * 1.5, width=w * 1.5, height=h * 1.5)

        def art(node, material, box):
            doc.bind(node + ".art", node, "image", _sel(visible, f"q4-decl/jk{title}/controls/" + material, ""))
            return picture(node, "", {**box, "pointer-events": keyword("none")}, fit="fill")

        def key(index):
            return "#str_" + str((91210800 if ja else 90070800) + index)

        def text(index, box, ink, size=19):
            return label(name + str(index), key(index), {**box, **typeface("profont", size, 24, ink),
                         "text-align": keyword("center"), "pointer-events": keyword("none"), "overflow": keyword("hidden")})

        # The MP warnings are overlays on the 640x480 parent. Outcast's
        # campaign frame has an extra one-unit inset.
        inset = int(not ja and not arena)
        gold = [.79, .64, .22, 1]
        if ja:
            box = rect(100, 100, 440, 320) if arena else rect(100, 120, 440, 300)
            strip = rect(120, 129 if arena else 130, 400, 20)
            first, second = (230, 250) if arena else (240, 260)
        else:
            box = rect(100 + inset, 120 + inset, 440, 320)
            strip = rect(195 + inset, 149 + inset, 250, 20)
            first, second = 230 + inset, 300 + inset
        body = (gold if arena else white) if ja else [1, 1, 0, 1]
        nodes = [art(name + "-box", "menu_boxred", box),
                 art(name + "-strip", "menu_blendbox", strip),
                 text(0, strip, [.549, .854, 1, 1] if ja and not arena else white, 16),
                 text(1, rect(115, first, 410, 20 if ja else 60), body, 17 if ja else 19),
                 text(2, rect(115, second, 410, 60), body)]
        for index, event in ((3, "discard"), (5, "applyExit")):
            button = name + "-" + event
            ink = [.79, .64, .22, 1] if ja else yellow
            glow = art(button + "-glow", "menu_buttonback", {**FULL, "opacity": number(0)})
            caption = text(index, {**FULL, "margin-top": length(6 if ja else 12)}, ink)
            states = doc.states(button, {
                state: [(glow["id"], "opacity", number(1 if hot else 0)),
                        (caption["id"], "color", colour(white if hot else ink))]
                for state, hot in (("default", False), ("hover", True), ("focus", True), ("pressed", True), ("disabled", False))
            })
            enabled = can_apply if index == 5 else live
            doc.bind(button + ".enabled", button, "enabled", enabled)
            doc.bind(button + ".opacity", button, "opacity", _sel(enabled, 1, .35))
            hint = text(index + 1, rect(10, (434 if arena else 360) if ja else 450, 620, 20),
                        ([.79, .64, .22, .7] if arena else [1, .682, 0, .8]) if ja else yellow, 16)
            doc.bind(button + ".hint", hint["id"], "display",
                     _sel(_eq(_s(hint_state), index), "block", "none"))
            hint["properties"]["display"] = keyword("none")
            nodes.append(hint)
            x = 180 if index == 3 else 340
            nodes.append(group(button, {**rect(x + inset, 380 if ja and not arena else 386 + inset, 120, 24 if ja else 32),
                                        "opacity": number(1)},
                               [glow, caption], control={"role": "button", "label": key(index), "event": ("jk-" + event if setup else event),
                                                         "detail": index, "states": states}))
        frame = group(name + "-frame", classic_menu.canvas(clip=False), nodes)
        doc.bind(name + ".visible", name, "display", _sel(visible, "block", "none"))
        pages.append(group(name, {**FULL, "display": keyword("none"), "background-color": colour([0, 0, 0, .65])},
                           [frame], modal={"initialFocus": name + "-discard", "back": "jk-cancel-tail" if setup else "continueEditing"}))
    return pages


def _campaign_layers(academy):
    return [
        ("main_centerblue", 156, 154, 320, 240), ("menu_side_text", 0, 0, 160, 480),
        ("menu_side_text_right", 480, 0, 160, 480), ("main_background", 0, 0, 640, 480),
        ("jediacademy", 107, 8, 428, 112),
        ("menu_boxes_left", 0, 50, 320, 160), ("menu_boxes_right", 320, 50, 320, 160),
        ("menu_blendbox", 100, 164, 440, 16),
    ] if academy else [
        ("menu1", 0, 0, 640, 480), ("menu3", 30, 0, 90, 480), ("menu4", 143, 12, 470, 93),
        ("menu2", -425, -185, 1000, 1000), ("menu2b", -225, 15, 600, 600),
        ("menu_line", 125, 136, 500, 4), ("menu_blendbox", 150, 145, 450, 16),
    ]


def campaign_bindings(doc, root):
    """PC controls.menu uses section-local rows. Keep the gaps between action families."""
    arena = _s("jk.arena")
    doc.state["jk.arena"] = {"type": "boolean", "initial": False}
    doc.state["jk.deviceTitle"] = {"type": "number", "initial": 0}
    doc.state["jk.route"] = {"type": "string", "initial": ""}
    doc.session("campaignMenu", "campaignMenu")
    doc.events["jkReturnDevices"] = [{"op": "if", "condition": _eq(_s("jk.bindTitle"), 3),
        "then": [{"op": "focus", "control": "jk3-bindings-devices"}],
        "else": [{"op": "focus", "control": "jk2-bindings-devices"}]}]
    doc.state["jk.bindTitle"] = {"type": "number", "initial": 0}
    doc.state["jk.bindAlpha"] = {"type": "number", "initial": 0}
    doc.state["jk.fadeGroup"] = {"type": "number", "initial": -1}
    doc.state["jk.fadeStep"] = {"type": "number", "initial": 0}
    doc.state["jk.fadeNext"] = {"type": "number", "initial": 0}
    doc.state["jk.bindGroup"] = {"type": "number", "initial": 0}
    title = _s("jk.bindTitle")
    stock = _eq(title, 0)
    for node in root["children"]:
        if node["id"] not in ("controllerTestModal", "tooltip"):
            node["properties"].setdefault("display", keyword("block"))
            doc.bind(node["id"] + ".classic", node["id"], "display",
                     _sel(stock, node["properties"].get("display", {}).get("value", "block"), "none"))
    doc.events["jkBindings"] = [{"op": "if", "condition": _eq(title, 3),
        "then": [{"op": "setState", "values": {"jk.bindGroup": 0}}, {"op": "focus", "control": "jk-bind-0-3"}],
        "else": [{"op": "setState", "values": {"jk.bindGroup": 2}}, {"op": "focus", "control": "jk-bind-30-2"}]}]

    for event in ("jkBindings", "jkReturnDevices"):
        campaign = doc.events[event]
        def arena_ids(value):
            if isinstance(value, dict):
                return {k: (v + "mp" if k == "control" else arena_ids(v)) for k, v in value.items()}
            return [arena_ids(v) for v in value] if isinstance(value, list) else value
        doc.events[event] = [{"op": "if", "condition": arena, "then": arena_ids(campaign), "else": campaign}]

    def rect(x, y, w, h):
        return absolute(left=x * 1.5, top=y * 1.5, width=w * 1.5, height=h * 1.5)

    def text(name, key, box, ink, align="center", size=18):
        return label(name, key, {**box, **typeface("profont", size, 1.5 * pitch, ink),
                     "pointer-events": keyword("none"), "text-align": keyword(align),
                     "white-space": keyword("nowrap"), "overflow": keyword("hidden")})

    def button(name, box, children, steps):
        states = doc.states(name, {
            state: [(child["id"], "color", colour(hot if active else idle)) for child in children]
            for state, active in (("default", False), ("hover", True), ("focus", True), ("pressed", True), ("disabled", False))
        })
        doc.events[name] = steps
        return group(name, box, children, control={"role": "button", "label": children[0]["properties"]["text"]["value"],
                                                  "states": states, "event": name})

    _logo_state(doc)
    doc.state["jk.bindHint"] = {"type": "number", "initial": -1}
    doc.state["jk.bindPending"] = {"type": "boolean", "initial": False}
    doc.state["jk.bindStatus"] = {"type": "string", "initial": ""}
    doc.detail = {"state": "jk.bindHint", "none": -1}
    doc.state["jk.inputStep"] = {"type": "number", "initial": 0}
    doc.session("jkControlItem", "jkControlItem")
    for verb in ("jkSensitivity", "jkDeadZone"):
        doc.actions[verb] = {"operation": "session.menuValue", "input": "number",
                             "arguments": {"command": verb, "value": {"input": "value"}}}
    for i in range(11):
        doc.state[f"jk.input{i}"] = {"type": "number", "initial": 0}
        doc.state[f"jk.available{i}"] = {"type": "boolean", "initial": False}

    def change(step):
        return [{"op": "setState", "values": {"jk.inputStep": step}}, {"op": "action", "action": "jkControlItem"}]

    def describe(node, key, strip=True):
        ident = node["id"]
        node["control"]["detail"] = key
        active = _eq(_s("jk.bindHint"), key)
        if not mp:
            active = _and(active, _not(_s("jk.bindPending")))
        hint = text(ident + "-hint", f"#str_{base + 201}" if mp and ident.startswith("jk-bind-") else f"#str_{key}", rect(10, 416, 620, 22) if ja else rect(125, 415, 500, 22),
                    [1, .682, 0, .8] if ja else [.235, .882, .847, 1], size=18 if ja else 15)
        if mp and ident.startswith("jk-bind-"):
            field = "jk.hint" + ident.split("-")[2]
            doc.state[field] = {"type": "string", "initial": ""}
            doc.bind(ident + ".description", hint["id"], "text", _s(field))
        hint["properties"]["display"] = keyword("none")
        doc.bind(ident + ".hint", hint["id"], "display", _sel(active, "block", "none"))
        layers.append(hint)
        if strip:
            # Item_TextColor advances foreColor before applying focusColor.
            # Only Academy's campaign page resets group alpha on selection.
            if ja and not mp:
                for child in node["children"]:
                    if "text" in child["properties"]:
                        child["properties"]["opacity"] = number(1)
                        doc.bind(child["id"] + ".fade", child["id"], "opacity",
                                 _sel(active, 1, _s("jk.bindAlpha")))
            strip_box = rect(0, 0, 340, 20) if ja and not mp else FULL
            light = picture(ident + "-strip", "", {**strip_box, "pointer-events": keyword("none")}, fit="fill")
            doc.bind(ident + ".strip", light["id"], "image",
                     _sel(_and(visible, active), f"q4-decl/jk{game}/controls/menu_blendbox", ""))
            node["children"].insert(0, light)
        return node

    def preference(i, y, offset, description=None):
        name = f"{prefix}input-{i}"
        field = f"jk.input{i}"
        edge = 174 if ja else 151
        key = base + offset
        box = rect(260 if ja else 305, y, 340 if ja else 300, pitch)
        caption = text(name + "-label", f"#str_{key}", rect(0, 0, edge, pitch), idle, "right", 16 if ja else 14)
        parts = [caption]
        threshold = 5 if mp else 6
        slider = i in (threshold, 2 if ja and not mp else 1)
        if not slider:
            choices = ((320, 321, 322) if ja else (322, 323, 324)) if i == 10 else ((326, 325) if ja else (328, 327))
            for index, value in enumerate(choices):
                child = text(f"{name}-choice{index}", f"#str_{base + value}",
                             rect(edge + 6, 0, 140, pitch), idle, "left", 16)
                child["properties"]["display"] = keyword("none")
                parts.append(child)
                doc.bind(child["id"] + ".show", child["id"], "display",
                         _sel(_eq(_s(field), index), "block", "none"))
            doc.events["onRightClick::" + name] = change(-i - 1)
        node = button(name, box, parts, change(i + 1))
        doc.bind(name + ".enabled", name, "enabled", _s(f"jk.available{i}"))
        if slider:
            rail = slider_part(name + "-rail", rect(6, 0, 128, 16), False, doc, show=visible)
            knob = slider_part(name + "-knob", FULL, True, doc, show=visible)
            thumb = group(name + "-thumb", rect(0, 0, 12, 16), [knob])
            fill = group(name + "-fill", rect(0, 0, 0, 16))
            node["children"].append(group(name + "-track", rect(edge + 2, 0, 140, 16), [rail, fill, thumb]))
            node["children"].append(text(name + "-value", f"#str_{key}", {**rect(0, 0, 1, 1), "display": keyword("none")}, idle))
            del doc.events[name], node["control"]["event"]
            node["control"].update(role="slider", action="jkDeadZone" if i == threshold else "jkSensitivity", value=_s(field),
                                   minimum=5 if i == threshold else 2, maximum=75 if i == threshold else 30, step=1,
                                   decimals=0, orientation="horizontal",
                                   parts={part: name + "-" + part for part in ("track", "thumb", "fill", "value")})
        return describe(node, base + description if description else key + 1)

    for game, mp in ((2, False), (3, False), (2, True), (3, True)):
        suffix = "mp" if mp else ""
        ja = game == 3
        visible = _and(_eq(title, game), arena if mp else _not(arena))
        base = 91209000 if ja else 90069000
        prefix = f"jk{game}-bindings-" + ("arena-" if mp else "")
        idle = [.615, .615, .956, 1] if ja else [1, 1, 1, 1]
        hot = [1, 1, 1, 1] if ja else [.235, .882, .847, 1]
        pitch = 14 if ja else 20
        layers = []
        for leaf, x, y, w, h in _campaign_layers(ja):
            name = prefix + leaf
            if leaf == "menu1":
                continue
            if leaf == "menu3":
                layers.append(classic_menu.outcast_beam(name, (x, y, w, h), False))
                continue
            layers.append(picture(name, "", {**rect(x, y, w, h), "pointer-events": keyword("none")}, fit="fill"))
            doc.bind(name + ".image", name, "image", _sel(visible, f"q4-decl/jk{game}/controls/{leaf}", ""))
        layers.append(text(prefix + "heading", f"#str_{base + (4 if ja else 2)}",
                           rect(100 if ja else 150, 164 if ja else 143, 450, 21), [1, 1, 1, 1]))
        # Group ID, tab label, first binding label, occupied lines.
        sections = ([(0, 5, 7, (*range(8), 11, 12)), (1, 100, 104, (0, 1, 2, 4, 8, 9, 10, 11)),
                     (2, 102, 120, range(13)), (3, 200, 206, range(15)), (5, 202, 236, (0, 2, 3, 4, 5))]
                    if ja else
                    [(2, 100, 104, range(12)), (3, 200, 208, (*range(7), 8, 9, 10)),
                     (1, 102, 128, (0, 1, 2, 4, 6, 7, 8, 9, 11)), (0, 3, 5, range(10)),
                     (4, 202, 228, (1, 2, 3, 4, 5, 7, 8, 9)), (5, 204, 244, (1, 3, 4, 5, 6))])
        if not ja:
            layers.insert(3, _emblem(doc, prefix + "logo", visible, rect(-122, 49, 398, 398)))
            for layer, intensity in ((layers[2], .5), (layers[4], .25)):
                layer["properties"]["image-color"] = colour([intensity, intensity, intensity, 1])
        sections.extend([(7, 300, 0, ()), (6, 204 if ja else 206, 246, (3,) if ja else ())])
        if mp:
            # The second Force page occupies the campaign Quick slot.
            # Both front ends leave gaps around use, chat and alignments.
            sections = ([(0, 5, 7, (*range(8), 11, 12)), (1, 100, 104, (0, 1, 2, 4, 5, 6, 7, 9, 10, 11, 12)),
                         (2, 102, 120, range(13)), (3, 248, 206, (0, 1, 2, 3, 8, 9, 10)),
                         (5, 249, 220, (*range(5), 6, 7, 8, 9, 10)), (7, 300, 0, ()),
                         (6, 204, 261, (*range(3, 10), 11, 12, 13, 14, 15))]
                        if ja else
                        [(2, 100, 104, range(12)), (3, 254, 208, (1, 2, 3, 4, 8, 9, 10)),
                         (5, 255, 258, range(1, 11)), (1, 102, 128, (1, 2, 3, 5, 6, 7, 8, 10)),
                         (0, 3, 5, range(1, 11)), (4, 202, 273, (1, 2, 3, 4, 6, 7, 8)),
                         (7, 300, 0, ()), (6, 206, 278, (4, 5, 7, 8, 10))])
        for pos, (section, heading, first, lines) in enumerate(sections):
            tab = prefix + str(section)
            top = 185 + 24 * pos if ja else 173 + 30 * pos
            tint = [1, .682, 0, 1] if ja else [.65, .65, 1, 1]
            # Academy SP moves a single oversized glow. The MP page uses
            # individual glows extending ten units past their hit regions.
            wide = ja and not mp and section == 0
            # Keep the right alignment and extend Academy into the empty
            # margin. The Outcast emblem occupies that space, so its longer
            # SP headings can use two lines within the existing row.
            left = 28 if ja else 120
            width = (260 if wide else 250) - left if ja else 170
            wrap = not ja and not mp and section in (3, 5)
            label_box = rect(0, 2 if ja else 5, width - (10 if wide or (ja and mp) else 0), 24)
            if wrap:
                label_box = rect(0, 0, width, 30)
            size = 18 if wrap else 21
            caption = text(tab + "-label", f"#str_{base + heading}", label_box, tint, "right", size)
            first_control = f"jk-bind-{15 * section}-{game}{suffix}" if lines and section != 6 else f"{prefix}input-{9 if section == 6 else 0}"
            entry = button(tab, rect(left, top, width, 24 if ja else 30), [caption], [
                {"op": "setState", "values": {"jk.bindGroup": section}}, *change(0),
                {"op": "focus", "control": first_control}])
            detail = base + (201 if mp and section in (3, 5) else heading + 1)
            glow_box = (rect(0, 0, width + 10, 24) if mp else rect(0, -1, 260 - left, 26)) if ja else FULL
            glow = picture(tab + "-glow", "", {**glow_box, "pointer-events": keyword("none")}, fit="fill")
            doc.bind(tab + ".glow", glow["id"], "image",
                     _sel(visible, f"q4-decl/jk{game}/controls/menu_blendbox2", ""))
            entry["children"].insert(0, glow)
            # The two Force tabs share a description but have separate focus.
            selected = _eq(_s("jk.bindGroup"), section)
            white = text(tab + "-selected", f"#str_{base + heading}", label_box, [1, 1, 1, 1], "right", size)
            for child, active in ((caption, False), (white, True)):
                if wrap:
                    child["properties"].update({"white-space": keyword("normal"), "line-height": length(22)})
                child["properties"]["display"] = keyword("none")
                doc.bind(child["id"] + ".visible", child["id"], "display",
                         _sel(selected, "block" if active else "none", "none" if active else "block"))
            entry["children"].append(white)
            glow["properties"]["opacity"] = number(0)
            entry["control"]["states"] = doc.states(tab + "-selection", {
                state: [(glow["id"], "opacity", number(1 if focused else 0)),
                        (caption["id"], "color", colour([1, 1, 1, 1] if focused else tint))]
                for state, focused in (("default", False), ("hover", True), ("focus", True),
                                       ("pressed", True), ("disabled", False))
            })
            layers.append(describe(entry, detail, False))
            rows = []
            if mp and section == 7:
                positions = (188, 216, 244, 258, 300, 328, 356, 370) if ja else (191, 211, 231, 251, 311, 331, 351, 371)
                labels = (327, 306, 329, 304, 308, 314, 310, 312) if ja else (302, 304, 329, 308, 312, 314, 316, 318)
                for i, (y, key) in enumerate(zip(positions, labels)):
                    rows.append(preference(i, y, key, (303 if ja else 307) if i == 2 else None))
            elif section == 7:
                positions = (202, 216, 230, 258, 272, 286, 300, 328) if ja else (191, 211, 231, 251, 271, 311, 331, 351, 371)
                rows.extend(preference(i, y, 302 + 2 * i) for i, y in enumerate(positions))
            elif section == 6:
                rows.append(preference(9, 188 if ja else 191, 318 if ja else 320))
                rows.append(preference(10, 202 if ja else 211, 323 if ja else 325))
            for row, line in enumerate(lines):
                index = 15 * section + row
                name = f"jk-bind-{index}-{game}{suffix}"
                # Movement needs space for simultaneous keyboard and pad bindings.
                # Weapon names combine both melee choices in a single row.
                width, size = (174, 16) if ja else (151, 13)
                if section == 2:
                    width, size = 210, 12
                elif section in (1, 3, 4):
                    width, size = 174, 14
                elif section not in (0, 5):
                    size = 16
                key = f"#str_{base + (heading if mp else first + row * 2)}"
                caption = text(name + "-label", key, rect(0, 0, width, pitch), idle, "right", size)
                if mp:
                    # Reuse the converter's localized MP labels. The row
                    # sequence differs from the string bank in both games.
                    doc.state[f"jk.label{index}"] = {"type": "string", "initial": ""}
                    doc.bind(name + ".label", caption["id"], "text", _s(f"jk.label{index}"))
                # The native list combines keyboard and controller bindings.
                # Keep the retail text origin and use the spare right margin.
                row_width = 356 if ja else 330
                keys = text(name + "-keys", key, rect(width + 6, 0, row_width - width - 8, pitch), idle, "left", 15)
                for field_label in (caption, keys):
                    field_label["properties"]["text-overflow"] = keyword("ellipsis")
                field = f"jk.keys{index}"
                doc.state[field] = {"type": "string", "initial": ""}
                doc.bind(name + ".keys", keys["id"], "text", _s(field))
                y = (188 if ja else 171) + pitch * line
                if mp and ja and ((section == 5 and row == 9) or (section == 6 and row >= 9)):
                    y += 2
                box = rect(260 if ja else 305, y, row_width, pitch)
                rows.append(describe(button(name, box, [caption, keys], [{"op": "action", "action": "controlsBind"}]), (10000 + index if mp else base + first + row * 2 + 1)))
            panel = tab + "-panel"
            layers.append(group(panel, {**FULL, "display": keyword("none")}, rows))
            doc.bind(panel + ".show", panel, "display", _sel(_eq(_s("jk.bindGroup"), section), "block", "none"))
        # The toolbar is independent of the lower binding groups. The
        # active Controls item is decorative, including in Outcast.
        x = (7, 170, 340, 502) if ja else (115, 245, 375, 505)
        y = 126 if ja else 115
        bar = 91209400 if ja else 90069400
        start = 91210900 if ja else 90070900
        top = [("new", start, x[0], y), ("load", bar + 2, x[1], y),
               ("controls", bar + 4, x[2], y), ("settings", bar + 6, x[3], y),
               ("exit", bar + 8, 255 if ja else 115, 444)]
        if mp:
            bank = 91211200 if ja else 90071200
            top = [("play", bank, x[0], y), ("controls", bank + 4, x[2], y),
                   ("settings", bank + 6, x[3], y), ("exit", bank + 8, 255 if ja else 115, 444)]
            if ja:
                top.append(("profile", 91211309, x[1], y))
            else:
                top.append(("rules", bank + 2, x[1], y))
        elif ja:
            top.append(("back", 91210100, 59, 444))
        for route, key, left, line in top:
            name = prefix + route
            current = route == "controls"
            # controls.menu moves the highlight beyond New and Load without enlarging their hit boxes.
            highlight = rect(0, -2, 130, 30) if ja and not mp and route in ("new", "load") else FULL
            glow = picture(name + "-glow", "", {**highlight, "opacity": number(1 if current else 0),
                                                "pointer-events": keyword("none")}, fit="fill")
            doc.bind(name + ".glow", glow["id"], "image", _sel(visible, f"q4-decl/jk{game}/controls/menu_buttonback", ""))
            caption = text(name + "-label", f"#str_{key}", rect(0, (24 - pitch) / 2, 130, pitch),
                           [1, 1, 1, 1] if current else tint, size=20)
            box = rect(left, line, 130, 24)
            if current:
                layers.append(group(name, box, [glow, caption]))
                continue
            states = doc.states(name, {
                state: [(glow["id"], "opacity", number(1 if active else 0)),
                        (caption["id"], "color", colour([1, 1, 1, 1] if active else tint))]
                for state, active in (("default", False), ("hover", True), ("focus", True), ("pressed", True), ("disabled", False))
            })
            doc.events[name] = [{"op": "setState", "values": {"jk.route": route}},
                                {"op": "action", "action": "back" if route == "back" else "campaignMenu"}]
            layers.append(describe(group(name, box, [glow, caption], control={
                "role": "button", "label": f"#str_{key}", "states": states, "event": name}), key + 1, False))

        if not mp:
            # controls.menu ownerdraw 250, centred at (375, 425) in both titles.
            name = prefix + "status"
            status = text(name, "#str_07000", rect(110, 425, 530, pitch), [1, 1, 0, 1], size=20 if ja else 16)
            status["properties"]["display"] = keyword("none")
            doc.bind(name + ".message", name, "text", _s("jk.bindStatus"))
            doc.bind(name + ".show", name, "display", _sel(_s("jk.bindPending"), "block", "none"))
            layers.append(status)

        # Keep access to native device calibration outside Raven's tabs.
        name = f"jk{game}-bindings-devices{suffix}"
        layers.append(button(name, rect(410, 444, 210, 26), [
            text(name + "-label", "#str_200083", rect(0, 0, 210, 25), idle, size=21)], [
                {"op": "setState", "values": {"jk.deviceTitle": game, "jk.bindTitle": 0}},
                *doc.events["tab_mouse"], {"op": "focus", "control": "tab-mouse"}]))
        frame = prefix + "page"
        layer = group(frame, {**classic_menu.canvas(), "display": keyword("none")}, layers)
        doc.bind(frame + ".show", frame, "display", _sel(visible, "block", "none"))
        background = academy_ui.sky if ja else classic_menu.outcast_sky
        root["children"].extend(classic_menu.wide_frame(doc, layer, visible, background,
                                                        ("onActivate", "jkBindings", "jkReturnDevices")))


def _game_panel(doc, prefix, ja, caption, rect, detail, arena=False):
    """The PC setup.menu options group. Numeric row IDs match the native page."""
    panel = prefix + ("arena-options" if arena else "options")
    base = 91210200 if ja else 90070200
    x, w, height = (260, 340, 14) if ja else (294, 340, 20)
    idle = [.615, .615, .956, 1] if ja else [1, 1, 1, 1]
    hot = [1, 1, 1, 1] if ja else [.235, .882, .847, 1]
    toggle = (9, 10) if ja else (4, 5)
    if arena:
        # The PC multiplayer menu replaces the campaign combat options.
        options = [
            (44, 188 if ja else 171, 23 if ja else 18, toggle),
            (45, 202 if ja else 191, 25 if ja else 20, toggle),
            (56, 216 if ja else 211, 57 if ja else 47, toggle),
            (57, 230 if ja else 231, 59 if ja else 49, toggle),
            (58, 244 if ja else 251, 63 if ja else 53, (61, 62) if ja else (51, 52)),
            (59, 258 if ja else 271, 65 if ja else 55, toggle),
            (60, 272 if ja else 291, 67 if ja else 57, toggle),
            (50, 286 if ja else 311, 45 if ja else 37, toggle[::-1]),
            (62, 300 if ja else 331, 0, toggle),
        ]
        if ja:
            options.append((55, 314, 41, (9, 38, 39, 40)))
        options.extend([
            (51, 328 if ja else 371, 47 if ja else 39, range(15)),
            (52, 342 if ja else 351, 50 if ja else 41, (100, 49, 101, 102) if ja else (103, 104, 105, 106)),
        ])
        options.sort(key=lambda entry: entry[1])
    else:
        options = [
            (44, 188 if ja else 171, 23 if ja else 18, toggle),
            (45, 202 if ja else 191, 25 if ja else 20, toggle),
            (46, 216 if ja else 211, 34 if ja else 29, range(27, 34) if ja else range(22, 29)),
        ]
        if not ja:
            options.append((47, 231, 31, toggle))
        options.append((48, 244 if ja else 251, 36 if ja else 33, toggle))
        if ja:
            options.append((55, 258, 41, (9, 38, 39, 40)))
        options.extend([
            (49, 272 if ja else 291, 43 if ja else 35, toggle),
            (50, 286 if ja else 311, 45 if ja else 37, toggle[::-1]),
            (51, 314 if ja else 351, 47 if ja else 39, range(15)),
            (52, 328 if ja else 371, 50 if ja else 41, (100, 49, 101, 102) if ja else (103, 104, 105, 106)),
            (53, 342 if ja else 391, 53 if ja else 45, (4, 52) if ja else (43, 44)),
        ])
    nodes = []
    for row, y, offset, choices in options:
        name = f"{panel}-{row}"
        key = (91211227 if ja else 90071227) if row == 62 else base + offset
        # Binary rows can give their translated caption more of the value
        # column. Dropdowns keep the full popup width and arrow clearance.
        edge = 174 if len(choices) > 2 else 208
        size = 14 if row == 46 else 15
        text = caption(name + "-label", key, rect(0, 0 if ja else -2, edge, height + 4),
                       idle, size, "right")
        field = f"jk.choice{row}"
        doc.state[field] = {"type": "number", "initial": -1}
        children = [text]
        if len(choices) > 2:
            verb = {46: "jkChoice46", 51: "jkLanguage", 52: "jkVoice", 55: "jkFootsteps"}[row]
            entries = [(f"#str_{(989910 if row == 51 else base) + value}", index)
                       for index, value in enumerate(choices)]
            control = classic_menu.dropdown(doc, panel, name, verb, entries, _s(field), children, caption, gameplay=True)
            states = classic_menu.focus_states(doc, name, text, idle, active=hot)
            props = rect(x, y, w, height)
            if row == 52:
                props["display"] = keyword("none")
                doc.bind(name + ".show", name, "display", _sel(_s("jk.hideVoice"), "none", "block"))
            nodes.append(group(name, props, children, control={
                **control, "label": "#str_" + str(key), "states": states}))
            continue
        # The retail subtitle list omits dialogue (g_subtitles 1), the
        # campaign default. Display On for this unlisted current selection
        # without changing either the imported cycle or the player's cvar.
        labels = list(enumerate(choices))
        if ja and row == 53:
            labels.append((-1, 10))
        for index, value in labels:
            ident = f"{name}-choice{index}"
            box = {**rect(edge + 8, 0 if ja else -2, w - edge - 8, height + 5), "display": keyword("none")}
            children.append(caption(ident, (989910 if row == 51 else base) + value, box, idle,
                                    13 if row in (46, 55) else 16, "left"))
            doc.bind(ident + ".show", ident, "display", _sel(_eq(_s(field), index), "block", "none"))
        states = doc.states(name, {
            state: [(child["id"], "color", colour(hot if active else idle)) for child in children]
            for state, active in (("default", False), ("hover", True), ("focus", True), ("pressed", True), ("disabled", False))
        })
        for event, step in ((name, row), ("onRightClick::" + name, -row)):
            doc.events[event] = [{"op": "setState", "values": {"jk.option": step, "jk.optionTitle": 3 if ja else 2}},
                                 {"op": "action", "action": "jkOptions"}]
        props = rect(x, y, w, height)
        if row in (49, 52):
            props["display"] = keyword("none")
            doc.bind(name + ".show", name, "display", _sel(_s("jk.censored" if row == 49 else "jk.hideVoice"), "none", "block"))
        nodes.append(group(name, props, children, control={
            "role": "button", "label": "#str_" + str(key), "detail": detail(name, key + 1),
            "states": states, "event": name}))
    visible = _and(_s("jk.options"), _not(_s("jk.reset")))
    scope = _s("jk.arena") if arena else _not(_s("jk.arena"))
    doc.bind(panel + ".show", panel, "display", _sel(_and(visible, scope), "block", "none"))
    return group(panel, {**FULL, "display": keyword("none")}, nodes)


def _sound_panel(doc, prefix, ja, art, caption, rect, detail):
    """setup.menu's sound group uses the parent page, including its hint line."""
    panel = prefix + "mix"
    base = 91210167 if ja else 90070167
    x, w = (260, 340) if ja else (305, 300)
    idle = [.615, .615, .956, 1] if ja else [1, 1, 1, 1]
    hot = [1, 1, 1, 1] if ja else [.235, .882, .847, 1]
    rows = []
    for i, setting in enumerate(("volume", "music", "dialogue", "quality", "eax")):
        name = panel + "-" + setting
        y = 188 + 28 * i if ja else (191, 211, 231, 271, 311)[i]
        edge = 174 if ja else 165 if setting == "quality" else 154 if i < 3 else 120
        key = base + 2 * i
        text = caption(name + "-label", key, rect(0, 0 if ja else -2, edge, 18), idle, 18 if ja else 16, "right")
        children = [text]
        states = doc.states(name, {
            state: [(text["id"], "color", colour(hot if active else idle))]
            for state, active in (("default", False), ("hover", True), ("focus", True), ("pressed", True), ("disabled", False))
        })
        control = {"role": "button", "label": "#str_" + str(key), "states": states,
                   "detail": detail(name, key + int(i < 4))}
        if i < 3:
            # Item_Slider_Paint draws a 128-unit rail eight units past the label.
            # RmlUi counts the thumb width in the track's travel.
            rail = art(name + "-rail", "slider", rect(6, 0, 128, 16))
            thumb = group(name + "-thumb", rect(0, 0, 12, 16), [art(name + "-knob", "sliderthumb", FULL)])
            fill = group(name + "-fill", rect(0, 0, 0, 16))
            track = group(name + "-track", rect(edge + 2, 2, 140, 16), [rail, fill, thumb])
            number_text = caption(name + "-value", key, {**rect(0, 0, 1, 1), "display": keyword("none")}, idle)
            children.extend([track, number_text])
            control.update(role="slider", action="audio" + setting.title(), value=_s("audio." + setting),
                           minimum=0, maximum=100, step=1, decimals=0, orientation="horizontal",
                           parts={part: name + "-" + part for part in ("track", "thumb", "fill", "value")})
        elif i == 3:
            # The native mixer has no s_khz switch. Expose its actual device options here.
            control["action"] = "settingsAudio"
            children.append(caption(name + "-options", 229962, rect(edge + 8, 0, w - edge - 8, 20), idle, 17, "left"))
        else:
            control["action"] = "jkEax"
            for on in (0, 1):
                value = name + str(on)
                children.append(caption(value, (91210135 if ja else 90070133) + on,
                                        {**rect(edge + 8, 0, 120, 18), "display": keyword("none")}, idle, 18, "left"))
                doc.bind(value + ".show", value, "display", _sel(_eq(_s("audio.eax"), bool(on)), "block", "none"))
        box = rect(x, y, w, 14 if ja else 20)
        if not ja and setting == "dialogue":
            box["display"] = keyword("none")
            doc.bind(name + ".show", name, "display", _sel(_s("jk.arena"), "none", "block"))
        if ja and setting == "quality":
            box["display"] = keyword("none")
            doc.bind(name + ".show", name, "display", _sel(_eq(_s("audio.backend"), 1), "none", "block"))
        rows.append(group(name, box, children, control=control))
    if ja:
        # Academy hides the sample rate row with OpenAL. Keep device selection
        # reachable beneath the OpenAL badge without repurposing the EAX toggle.
        device = panel + "-device"
        text = caption(device + "-text", 229962, FULL, idle, 16)
        states = doc.states(device, {
            state: [(text["id"], "color", colour(hot if active else idle))]
            for state, active in (("default", False), ("hover", True), ("focus", True), ("pressed", True), ("disabled", False))
        })
        rows.append(group(device, {**rect(x, 386, w, 20), "display": keyword("none")}, [text],
                          control={"role": "button", "label": "#str_229962", "states": states, "action": "settingsAudio"}))
        doc.bind(device + ".show", device, "display", _sel(_eq(_s("audio.backend"), 1), "block", "none"))
    rows.append(art(panel + "-logo", "eax", rect(366, 316, 128, 64) if ja else rect(381, 331, 128, 64)))
    rows[-1]["properties"]["display"] = keyword("none")
    if ja:
        doc.bind(panel + ".logo-x", panel + "-logo", "left", _sel(_s("jk.arena"), 380*1.5, 366*1.5))
        doc.bind(panel + ".logo-y", panel + "-logo", "top", _sel(_s("jk.arena"), 320*1.5, 316*1.5))
    doc.bind(panel + ".eax", panel + "-logo", "display", _sel(_eq(_s("audio.backend"), 1), "block", "none"))
    doc.bind(panel + ".show", panel, "display", _sel(_and(_s("jk.mix"), _not(_s("jk.reset"))), "block", "none"))
    return group(panel, {**FULL, "display": keyword("none")}, rows)


def _driver_info(doc, prefix, ja, art, caption, rect, detail):
    """PC videodriver.menu, including Outcast's off-centre Done button."""
    panel = prefix + "driver"
    ink = [.79, .64, .22, 1] if ja else [.433, .703, .722, 1]
    key = 91210221 if ja else 90070216
    done = 91210700 if ja else 90070700
    normal = [.615, .615, .956, 1] if ja else [1, 1, 1, 1]

    def button(name, box, label_key, tint, action, hint=None):
        glow = rect(0, -1, 340, 20) if ja and hint is not None else FULL
        back = art(name + "-glow", "menu_buttonback", {**glow, "opacity": number(0)})
        text = caption(name + "-text", label_key, rect(0, (box[3] - 16) / 2, box[2], 18),
                       tint, 18 if label_key == done else 16)
        states = doc.states(name, {
            state: [(back["id"], "opacity", number(1 if hot else 0)),
                    (text["id"], "color", colour([1, 1, 1, 1] if hot else tint))]
            for state, hot in (("default", False), ("hover", True), ("focus", True), ("pressed", True), ("disabled", False))
        })
        props = {"role": "button", "label": "#str_" + str(label_key), "states": states, "action": action}
        if hint:
            props["detail"] = detail(name, hint)
        return group(name, rect(*box), [back, text], control=props)

    opener = button(panel + "-open", (260, 393, 340, 14) if ja else (320, 391, 270, 20),
                    key, normal, "jkDriver", key + 1)
    if ja:
        doc.bind(panel + ".driver-y", opener["id"], "top", _sel(_s("jk.arena"), 384*1.5, 393*1.5))
    layers = [art(panel + "-red", "menu_boxred", rect(100, 120, 440, 320))]
    for i in range(18):
        field = f"jk.driver{i}"
        doc.state[field] = {"type": "string", "initial": ""}
        y = 123 + (14 if ja else 0) + (15*i if i < 4 else 60 + (i-4)*16)
        ident = panel + "-line" + str(i)
        line = label(ident, "#str_200001", {**rect(110, y, 430, 16), **typeface("profont", 16 if ja else 15, 22, ink),
                     "white-space": keyword("nowrap"), "overflow": keyword("hidden"),
                     "pointer-events": keyword("none")})
        doc.bind(ident + ".value", ident, "text", _s(field))
        layers.append(line)
    layers.append(button(panel + "-done", (250, 413, 140, 24),
                         done, ink, "jkDriverDone"))
    doc.bind(panel + ".show", panel, "display", _sel(_s("jk.driver"), "block", "none"))
    return opener, group(panel, {**FULL, "display": keyword("none")}, layers,
                         modal={"initialFocus": panel + "-done", "back": "jk-driver-escape"})


def _video_panel(doc, prefix, ja, art, caption, rect, detail):
    """Keep display mode and restart decisions in the native System page."""
    panel = prefix + "video1"
    base = 91210113 if ja else 90070111
    nodes = classic_menu.graphics(doc, panel, caption, ja)

    def command(suffix, action, key, box, tint, hint=None):
        name = panel + suffix
        glow = art(name + "-glow", "menu_blendbox2" if suffix == "-apply" else "menu_buttonback",
                   {**FULL, "opacity": number(0)})
        text = caption(name + "-label", key, rect(0, (box[3]-16)/2, box[2], 20), tint, 16 if suffix == "-apply" and not ja else 17)
        states = doc.states(name, {
            state: [(glow["id"], "opacity", number(1 if hot else 0)),
                    (text["id"], "color", colour([1, 1, 1, 1] if hot else tint))]
            for state, hot in (("default", False), ("hover", True), ("focus", True), ("pressed", True), ("disabled", False))
        })
        control = {"role": "button", "label": "#str_" + str(key), "states": states, "action": action}
        if hint:
            control["detail"] = detail(name, hint)
        return group(name, rect(*box), [glow, text], control=control)

    apply = command("-apply", "jkApply", 42914 if ja else base + 44,
                    (264, 387, 332, 22) if ja else (120, 383, 170, 30), [1, .72, .12, 1] if ja else [1, 0, 0, 1])
    apply["properties"]["display"] = keyword("none")
    if not ja:
        apply["children"][1]["properties"]["text-align"] = keyword("right")
    doc.bind(panel + ".apply", apply["id"], "display", _sel(_s("jk.dirty"), "block", "none"))
    nodes.append(apply)
    confirm = []
    if not ja:
        red = art(panel + "-warning", "menu_boxred", rect(300, 171, 300, 250))
        red["properties"]["image-color"] = colour([1, 1, 1, .5])
        confirm.append(red)
    else:
        red = art(panel + "-warning", "menu_boxred", rect(260, 185, 342, 227))
        red["properties"]["display"] = keyword("none")
        doc.bind(panel + ".red", red["id"], "display", _sel(_s("jk.arena"), "block", "none"))
        confirm.append(red)
    confirm.append(caption(panel + "-prompt", 989982, rect(264 if ja else 300, 262, 332 if ja else 300, 24), [1, .77, .23, 1], 17))
    for suffix, action, index, left in (("-no", "jkApplyNo", 52, 305), ("-yes", "jkApplyYes", 50, 467)):
        confirm.append(command(suffix, action, (42501 if index == 50 else 42502) if ja else base + index, (left, 386, 120, 32),
                               [1, .682, 0, 1] if ja else [.65, .65, 1, 1], 91210184 if ja and index == 50 else base + index + 1))
        if ja:
            doc.bind(panel + suffix + ".top", confirm[-1]["id"], "top", _sel(_s("jk.arena"), 576, 579))
            if index == 52:
                doc.bind(panel + suffix + ".left", confirm[-1]["id"], "left", _sel(_s("jk.arena"), 412.5, 457.5))
    doc.bind(panel + ".confirm", panel + "-confirm", "display", _sel(_s("jk.confirm"), "block", "none"))
    doc.bind(panel + ".show", panel, "display",
             _sel(_and(_s("jk.video"), _and(_not(_s("jk.reset")), _not(_s("jk.confirm")))), "block", "none"))
    return [group(panel, {**FULL, "display": keyword("none")}, nodes),
            group(panel + "-confirm", {**FULL, "display": keyword("none")}, confirm,
                  modal={"initialFocus": panel + "-no", "back": "jk-apply-cancel"})]


# jamp/setup.menu has a separate grid from the in-match ingame_setup.menu.
_ARENA_VIDEO_Y = {36: 272, 37: 300, 43: 328, 39: 342, 40: 356}


def _more_video(doc, prefix, ja, art, caption, rect, detail):
    """The PC video2 group edits live controls without applying a Video 1 preset."""
    panel = prefix + "video2"
    base = 91210200 if ja else 90070200
    x, w, edge, height = (260, 340, 174, 14) if ja else (305, 300, 165, 20)
    idle = [.615, .615, .956, 1] if ja else [1, 1, 1, 1]
    hot = [1, 1, 1, 1] if ja else [.235, .882, .847, 1]
    nodes = [art(panel + "-grey", "greyscale", rect(290, 198, 280, 36) if ja else rect(310, 171, 280, 36))]
    for line in range(2):
        nodes.append(caption(panel + "-instruction" + str(line), base + 1 - line,
                             rect(x, (234 if ja else 211) + line * 14, w, 18), idle, 14 if ja else 13))
    toggle = (9, 10) if ja else (4, 5)
    options = ([(36, 267, 2, None), (38, 287, 7, (4, 5, 6)), (37, 301, 11, toggle),
                (39, 343, 17, toggle), (40, 359, 19, None)] if ja else
               [(36, 251, 2, None), (38, 271, 8, (100, 101, 102)), (41, 291, -35, toggle),
                (37, 311, 6, toggle), (39, 331, 10, toggle), (40, 351, 12, None)])
    if ja:
        options.insert(3, (43, 329, 15, toggle))
        doc.bind(panel + ".grey-x", panel + "-grey", "left", _sel(_s("jk.arena"), 280*1.5, 290*1.5))
        glow = panel + "-disabled13"
        # Authored glow is independent of HDR bloom. Keep the unsupported row disabled.
        nodes.append(caption(glow, base + 13, rect(x, 315, edge, 18), [.35, .35, .48, 1], 16, "right"))
        doc.bind(glow + ".top", glow, "top", _sel(_s("jk.arena"), 314*1.5, 315*1.5))
    for row, y, offset, choices in options:
        name = f"{panel}-{row}"
        key = base + offset
        text = caption(name + "-label", key, rect(0, 0 if ja else -2, edge, height + 4), idle, 12 if row == 41 else 14, "right")
        children = [text]
        control = {"role": "button", "label": "#str_" + str(key), "detail": detail(name, key + 1)}
        if choices:
            field = f"jk.choice{row}"
            doc.state[field] = {"type": "number", "initial": -1}
            for index, value in enumerate(choices):
                ident = name + "-choice" + str(index)
                box = {**rect(edge + 8, 0 if ja else -2, w - edge - 8, height + 5), "display": keyword("none")}
                children.append(caption(ident, base + value, box, idle, 16, "left"))
                doc.bind(ident + ".show", ident, "display", _sel(_eq(_s(field), index), "block", "none"))
            for event, step in ((name, row), ("onRightClick::" + name, -row)):
                doc.events[event] = [{"op": "setState", "values": {"jk.option": step, "jk.optionTitle": 3 if ja else 2}},
                                     {"op": "action", "action": "jkOptions"}]
            control["event"] = name
        control["states"] = doc.states(name, {
            state: [(child["id"], "color", colour(hot if active else idle)) for child in children]
            for state, active in (("default", False), ("hover", True), ("focus", True), ("pressed", True), ("disabled", False))
        })
        if not choices:
            rail = art(name + "-rail", "slider", rect(6, 0, 128, 16))
            thumb = group(name + "-thumb", rect(0, 0, 12, 16), [art(name + "-knob", "sliderthumb", FULL)])
            fill = group(name + "-fill", rect(0, 0, 0, 16))
            children.append(group(name + "-track", rect(edge + 2, 0, 140, 16), [rail, fill, thumb]))
            children.append(caption(name + "-value", key, {**rect(0, 0, 1, 1), "display": keyword("none")}, idle))
            setting, low, high = ("gamma", 50, 300) if row == 36 else ("filter", 1, 16)
            control.update(role="slider", action="jk" + setting.title(), value=_s("jk." + setting),
                           minimum=low, maximum=high, step=1, decimals=0, orientation="horizontal",
                           parts={part: name + "-" + part for part in ("track", "thumb", "fill", "value")})
        box = rect(x, y, w, height)
        if ja and row in _ARENA_VIDEO_Y:
            doc.bind(name + ".top", name, "top", _sel(_s("jk.arena"), _ARENA_VIDEO_Y[row]*1.5, y*1.5))
        if row == 40:
            # setup.menu hides this in SP but only disables it in the arena.
            box["display"] = keyword("none")
            doc.bind(name + ".show", name, "display",
                     _sel(_s("jk.arena"), "block", _sel(_s("jk.filterAvailable"), "block", "none")))
            doc.bind(name + ".enabled", name, "enabled", _s("jk.filterAvailable"))
        if row == 38:
            box["display"] = keyword("none")
            doc.bind(name + ".show", name, "display", _sel(_s("jk.arena"), "none", "block"))
        nodes.append(group(name, box, children, control=control))
    doc.bind(panel + ".show", panel, "display", _sel(_and(_s("jk.video2"), _not(_s("jk.reset"))), "block", "none"))
    return group(panel, {**FULL, "display": keyword("none")}, nodes)


def _setup_highlights(doc, page, ja, art, rect):
    """setup.menu shows named decorations, independent of the row hit boxes."""
    strips = []
    for row in page["children"]:
        detail = row.get("control", {}).get("detail")
        if detail is None or row["id"].endswith("-open"):
            continue
        # The Academy highlight grid starts two pixels below the text.
        # More Video and Video Sync instead reposition a taller button_glow.
        button = ja and (page["id"].endswith("video2") or row["id"].endswith("video1-27"))
        offset, height = (0, 20) if button or not ja else (2, 14)
        prop = row["properties"]
        name = row["id"] + "-strip"
        box = rect(0, 0, 0, height)
        box.update(left=prop["left"], width=prop["width"], top=length(prop["top"]["value"] + 1.5 * offset),
                   display=keyword("none"))
        strips.append(art(name, "menu_buttonback" if button else "menu_blendbox", box))
        selected = _eq(_s("summary.section"), detail)
        if ja and page["id"].endswith("video2"):
            arena_top = _ARENA_VIDEO_Y.get(int(row["id"].rsplit("-", 1)[1]))
            if arena_top is not None:
                # The arena uses highlight7 and highlight9..13 instead of
                # moving a taller campaign glow over neighboring rows.
                strip = name + "-arena"
                strips.append(art(strip, "menu_blendbox",
                                  {**rect(260, arena_top + 2, 340, 14), "display": keyword("none")}))
                doc.bind(strip + ".show", strip, "display", _sel(_and(_s("jk.arena"), selected), "block", "none"))
                selected = _and(_not(_s("jk.arena")), selected)
        if "display" in prop:
            # A hidden conditional control must also retire its decoration.
            gate = next(b["value"] for b in doc.bindings if b["id"] == row["id"] + ".show")
            selected = _and(selected, _eq(gate, "block"))
        doc.bind(name + ".show", name, "display", _sel(selected, "block", "none"))
    page["children"][:0] = strips


def classic_name_field(field, size, tint):
    # Keep the retained editor's composition, caret and selection parts.
    # Raven paints the name over the Setup background without a field box.
    for child in field["children"]:
        if child["id"].endswith(("-plate", "-wash", "-focus")):
            child["properties"] = {**child["properties"], "display": keyword("none")}
        if child["id"].endswith("-viewport"):
            for part in child["children"]:
                if part["id"].endswith("-field"):
                    part["properties"] = {**part["properties"], "display": keyword("none")}
                elif part["id"].endswith("-text"):
                    part["properties"] = {**part["properties"], **typeface("profont", size, 24, tint)}


def _outcast_player(doc, prefix, caption, rect, detail):
    """JK2MP setup.menu player group, including its four-wide horizontal feeder."""
    from retained_create_server import text_row
    live = _and(_s("jk.arena"), _and(_s("jk.player"), _not(_s("jk.reset"))))
    name = prefix + "profile-page"
    nodes = []
    white = [1, 1, 1, 1]
    doc.session("jkPlayer", "jkPlayer")
    for field in ("playerName", "blade", "head0", "head1", "head2", "head3"):
        doc.state["jk." + field] = {"type": "string", "initial": ""}
    for field in ("firstHead", "lastHead", "thumb", "selectedHead", "skin", "bladeColor", "playerAction"):
        doc.state["jk." + field] = {"type": "number", "initial": 0}

    def event(ident, action):
        doc.events[ident] = [{"op": "setState", "values": {"jk.playerAction": action}},
                             {"op": "action", "action": "jkPlayer"}]
        return ident

    event("jk-setup-player", 0)
    field = text_row(doc, name + "-name", "#str_90068001", 390, 82, "jk.playerName",
                     event("jk-name-apply", 8), 23, 30, color_escapes=True)
    field["properties"].update(rect(335, 191, 260, 20))
    field["control"]["detail"] = detail(field["id"], 90068002)
    classic_name_field(field, 17, white)
    nodes.append(field)

    def image(ident, path, box):
        doc.bind(ident + ".source", ident, "image", _sel(live, path, ""))
        return picture(ident, "", {**box, "pointer-events": keyword("none")}, fit="fill")

    def choice(suffix, action, key, hint, box, children):
        ident = name + "-" + suffix
        border = {"border-width": length(1.5), "border-color": colour([0, 0, 0, 0]),
                  "box-sizing": keyword("border-box")}
        states = doc.states(ident, {
            state: [(ident, "border-color", colour([.7, 0, 0, 1] if hot else [0, 0, 0, 0]))]
            for state, hot in (("default", False), ("hover", True), ("focus", True), ("pressed", True), ("disabled", False))
        })
        nodes.append(group(ident, {**box, **border}, children, control={
            "role": "button", "label": "#str_" + str(key), "detail": detail(ident, hint),
            "event": event(ident, action), "states": states}))

    # color1 skips cyan and ends in purple, unlike the stock text palette.
    blades = [("#str_41213", i) for i in (0, 1, 2, 3, 5)] + ["#str_990001"]
    for suffix, y, key, hint, verb, state, items in (
        ("saber", 231, 90068007, 90068008, "jkBladeColor", "bladeColor", blades),
        ("team", 291, 90068004, 90068005, "jkTeamSkin", "skin", ["#str_234004", "#str_981139", "#str_981140"]),
    ):
        ident = name + "-" + suffix
        light = classic_menu.highlight(ident + "-light", {**FULL, "opacity": number(0)})
        title = caption(ident + "-label", key, rect(0, 0, 166, 20), white, 14, "left")
        children = [light, title]
        control = classic_menu.dropdown(doc, name, ident, verb, [(item, i) for i, item in enumerate(items)],
                                        _s("jk." + state), children, caption, bounds=(168, 112))
        control.update(label="#str_" + str(key), detail=detail(ident, hint),
                       states=classic_menu.focus_states(doc, ident, title, white, light=light["id"]))
        nodes.append(group(ident, rect(300, y, 298, 20), children, control=control))
    nodes.append(image(name + "-blade", _s("jk.blade"), rect(467, 252, 106, 16)))
    for slot in range(4):
        ident = name + "-head" + str(slot)
        active = ident + "-selected"
        frame = group(active, {**FULL, "border-width": length(2), "border-color": colour(white),
                               "box-sizing": keyword("border-box"), "display": keyword("none"),
                               "pointer-events": keyword("none")}, [])
        doc.bind(active + ".show", active, "display", _sel(_eq(_s("jk.selectedHead"), slot), "block", "none"))
        source = _s("jk.head" + str(slot))
        choice("head" + str(slot), 4 + slot, 90068003, 90068006,
               {**rect(331 + 60 * slot, 312, 60, 60), "display": keyword("none")},
               [image(ident + "-icon", source, FULL), frame])
        doc.bind(ident + ".show", ident, "display", _sel(_eq(source, ""), "none", "block"))
    base = "q4-decl/jk2/player_setup/scrollbar"
    nodes.append(image(name + "-track", base, rect(347, 374, 208, 16)))
    nodes.append(image(name + "-thumb", base + "_thumb", rect(347, 374, 16, 16)))
    doc.bind(name + ".scroll", name + "-thumb", "left", _s("jk.thumb"))
    for direction, x, step in (("left", 331, -3), ("right", 555, 3)):
        choice(direction, step, 90068003, 90068006, rect(x, 374, 16, 16),
               [image(name + "-arrow-" + direction, base + "_arrow_" + direction, FULL)])
        doc.bind(name + "." + direction, name + "-" + direction, "enabled",
                 {"op": ">" if step < 0 else "<", "args": [_s("jk.firstHead"), 0 if step < 0 else _s("jk.lastHead")]})
    doc.bind(name + ".visible", name, "display", _sel(live, "block", "none"))
    return group(name, {**FULL, "display": keyword("none")}, nodes)


def _classic_mods(doc, prefix, ja, caption, rect):
    from build_retained_screens import MOD_ROWS

    # UI_FeederItemText shows the description only. Directory selection and
    # compatibility remain with the engine's native mod list.
    panel = prefix + "packages"
    x, y, w, h = (270, 196, 320, 176) if ja else (302, 184, 300, 200)
    rows = []
    for i in range(MOD_ROWS):
        row = panel + str(i)
        key = f"mods.row{i}.name"
        doc.state[key] = {"type": "string", "initial": ""}
        doc.state[f"mods.row{i}.version"] = {"type": "string", "initial": ""}
        mark = group(row + "-mark", {**FULL, "background-color": colour([.5, .5, .5, .5]),
                                     "pointer-events": keyword("none"), "display": keyword("none")}, [])
        doc.bind(row + ".mark", mark["id"], "display", _sel(_eq(_s("mods.selected"), i), "block", "none"))
        cells = [mark]
        for arena, tint in ((False, [.79, .64, .22, 1] if ja else [.65, .65, 1, 1]),
                            (True, [1, .682, 0, 1] if ja else [1, 1, 1, 1])):
            cell = caption(row + ("-mp" if arena else "-sp"), 230030, rect(4, 0, w - 20, 16), tint, 17, "left")
            cell["properties"]["display"] = keyword("none")
            if ja and arena:
                cell["properties"].update(rect(6, -2, w - 24, 16))
            doc.bind(cell["id"] + ".text", cell["id"], "text", _s(key))
            doc.bind(cell["id"] + ".scope", cell["id"], "display",
                     _sel(_s("jk.arena"), "block" if arena else "none", "none" if arena else "block"))
            cells.append(cell)
        doc.events[row] = [{"op": "setState", "values": {"mods.pick": i}}, {"op": "action", "action": "jkModPick"}]
        doc.bind(row + ".visible", row, "display", _sel(_eq(_s(key), ""), "none", "block"))
        if not ja:
            doc.bind(row + ".height", row, "height", _sel(_s("jk.arena"), 42, 24))
        states = doc.states(row, {
            state: [(row, "background-color", colour([1, 1, 1, .2 if hot else 0]))]
            for state, hot in (("default", False), ("hover", True), ("focus", True), ("pressed", True), ("disabled", False))
        })
        rows.append(group(row, {"position": keyword("relative"), "height": length(24), "width": length(1.5 * (w - 18)),
                                "display": keyword("none"), "background-color": colour([1, 1, 1, 0]),
                                "flex-shrink": number(0)}, cells,
                          control={"role": "button", "event": row, "label": "#str_230030", "states": states}))
    shown = _and(_s("jk.mods"), _not(_s("jk.reset")))
    doc.bind(panel + ".show", panel, "display", _sel(shown, "block", "none"))
    column = group(panel + "-rows", {**rect(0, 0, w - 18, h - 2), "overflow": keyword("auto")}, rows)
    scroll = classic_scrollbar(doc, panel + "-scroll", column["id"], "#str_230030",
                               _and(shown, _eq(_s("jk.setup"), 3 if ja else 2)), _eq(_s("jk.setup"), 3),
                               rect(w - 18, 0, 16, h - 2))
    return group(panel, {**rect(x, y, w, h), "display": keyword("none"), "box-sizing": keyword("border-box"),
                         "border-width": length(1.5), "border-color": colour([.5, .5, .5, .5]),
                         "background-color": colour([0, 0, .5, .25])}, [column, scroll])


def setup_pages(doc, stock_nodes):
    """The two setup.menu frames share the retained settings transactions."""
    _logo_state(doc)
    doc.state["jk.route"] = {"type": "string", "initial": ""}
    doc.state["jk.more"] = {"type": "boolean", "initial": False}
    doc.state["jk.mix"] = {"type": "boolean", "initial": False}
    doc.state["audio.backend"] = {"type": "number", "initial": 0}
    doc.state["audio.eax"] = {"type": "boolean", "initial": False}
    for verb in ("audioVolume", "audioMusic", "audioDialogue"):
        doc.state["audio." + verb[5:].lower()] = {"type": "number", "initial": 0}
        doc.actions[verb] = {"operation": "session.menuValue", "input": "number",
                             "arguments": {"command": verb, "value": {"input": "value"}}}
    doc.session("jkMixer", "jkMixer")
    doc.session("jkOptions", "jkOptions")
    doc.state["jk.options"] = {"type": "boolean", "initial": False}
    doc.state["jk.hideVoice"] = {"type": "boolean", "initial": False}
    doc.state["jk.censored"] = {"type": "boolean", "initial": False}
    doc.state["jk.option"] = {"type": "number", "initial": 0}
    doc.state["jk.paused"] = {"type": "boolean", "initial": False}
    doc.state["jk.optionTitle"] = {"type": "number", "initial": 0}
    doc.events["jk-setup-game"] = [{"op": "setState", "values": {"jk.option": 0}},
                                   {"op": "action", "action": "jkOptions"}]
    doc.session("jkEax", "jkEax")
    doc.state["jk.player"] = {"type": "boolean", "initial": False}
    doc.state["jk.reset"] = {"type": "boolean", "initial": False}
    stock = _eq(_s("jk.setup"), 0)
    doc.bind("jk.native.visible", "jk-native", "display", _sel(stock, "block", "none"))
    pages = [group("jk-native", {**FULL, "display": keyword("block")}, stock_nodes)]
    doc.events["jk-reset-hide"] = [{"op": "setState", "values": {"jk.reset": False}}]
    for action in ("jkMods", "jkModPick", "jkModLoad", "jkDefaultsPage", "jkDefaultsNo"):
        doc.session(action, action)
    doc.state["jk.mods"] = {"type": "boolean", "initial": False}
    doc.state["jk.resume"] = {"type": "boolean", "initial": False}
    for field in ("count", "selected", "pick"):
        doc.state["mods." + field] = {"type": "number", "initial": -1}
    for field in ("author", "date", "engine", "directory"):
        doc.state["mods." + field] = {"type": "string", "initial": ""}
    doc.events["jk-reset-no"] = [{"op": "action", "action": "jkDefaultsNo"}]
    doc.events["jk-reset-yes"] = [{"op": "action", "action": "settingsDefaults"}]
    doc.events["onDeactivate"].append({"op": "call", "event": "jk-reset-hide"})
    doc.state["jk.arena"] = {"type": "boolean", "initial": False}
    for route in ("new", "load", "controls", "exit", "back", "rules"):
        doc.events["jk-setup-" + route] = [{"op": "setState", "values": {"jk.route": route}},
                                           {"op": "action", "action": "back"}]
    doc.state["jk.driver"] = {"type": "boolean", "initial": False}
    for action in ("jkDriver", "jkDriverEscape", "jkDriverDone"):
        doc.session(action, action)
    doc.events["jk-driver-escape"] = [{"op": "action", "action": "jkDriverEscape"}]
    doc.state["jk.filterAvailable"] = {"type": "boolean", "initial": False}
    doc.state["jk.video2"] = {"type": "boolean", "initial": False}
    for verb in ("jkGamma", "jkFilter"):
        doc.state["jk." + verb[2:].lower()] = {"type": "number", "initial": 100 if verb == "jkGamma" else 1}
        doc.actions[verb] = {"operation": "session.menuValue", "input": "number",
                             "arguments": {"command": verb, "value": {"input": "value"}}}
    doc.events["jk-setup-more"] = [{"op": "setState", "values": {"jk.option": 35}},
                                   {"op": "action", "action": "jkOptions"}]
    for flag in ("video", "dirty", "defer", "confirm"):
        doc.state["jk." + flag] = {"type": "boolean", "initial": False}
    doc.state["jk.videoRow"] = {"type": "number", "initial": 0}
    doc.state["jk.tail"] = {"type": "string", "initial": ""}
    for verb in ("jkVideo", "jkApply", "jkApplyNo", "jkApplyYes", "jkKeep", "jkDiscard"):
        doc.session(verb, verb)
    doc.events["jk-setup-video"] = [{"op": "setState", "values": {"jk.videoRow": 0}},
                                    {"op": "action", "action": "jkVideo"}]
    for event, action in (("jk-apply-cancel", "jkApplyNo"), ("jk-cancel-tail", "back"), ("jk-discard", "jkDiscard"), ("jk-applyExit", "jkKeep")):
        doc.events[event] = [{"op": "action", "action": action}]

    def rect(x, y, w, h):
        return absolute(left=x * 1.5, top=y * 1.5, width=w * 1.5, height=h * 1.5)

    for title in (2, 3):
        ja = title == 3
        prefix = f"jk{title}-setup-"
        visible = _eq(_s("jk.setup"), title)
        white = [1, 1, 1, 1]
        ink = [1, .682, 0, 1] if ja else [.65, .65, 1, 1]
        bar = 91209400 if ja else 90069400
        start = 91210900 if ja else 90070900
        setup = 91210102 if ja else 90070100

        def art(node, material, box):
            if material in ("menu_buttonback", "menu_blendbox", "menu_blendbox2"):
                return classic_menu.highlight(node, box)
            if material in ("slider", "sliderthumb"):
                return slider_part(node, {**box, "pointer-events": keyword("none")},
                                   material == "sliderthumb", doc, show=visible)
            doc.bind(node + ".art", node, "image", _sel(visible, f"q4-decl/jk{title}/controls/" + material, ""))
            return picture(node, "", {**box, "pointer-events": keyword("none")}, fit="fill")

        def caption(node, key, box, color, size=19, align="center"):
            return label(node, "#str_" + str(key), {**box, **typeface("profont", size, 24, color),
                         "text-align": keyword(align), "white-space": keyword("nowrap"),
                         "overflow": keyword("hidden"), "pointer-events": keyword("none")})

        layers = _campaign_layers(ja)
        nodes = [classic_menu.outcast_beam(prefix + name, box, False) if name == "menu3" else
                 art(prefix + name, name, rect(*box)) for name, *box in layers
                 if name not in ("menu1", "main_background", "menu_boxes_left", "menu_boxes_right", "main_centerblue")]
        if ja:
            nodes.append(academy_ui.header(prefix + "rail"))
        if not ja:
            nodes.insert(3, _emblem(doc, prefix + "emblem", visible, rect(-122, 49, 398, 398)))
            for node, glow in ((nodes[2], .5), (nodes[4], .25)):
                node["properties"]["image-color"] = colour([glow, glow, glow, 1])
        nodes.append(caption(prefix + "title", 200009 if ja else setup, rect(*layers[-1][1:]), [.549, .854, 1, 1] if ja else white, 15))
        reset = [art(prefix + "red", "menu_boxred", rect(257, 182, 343, 228) if ja else rect(300, 171, 300, 250))]
        hints = []

        def description(name, hint):
            detail = 20 + len(hints)
            hint_id = name + "-hint"
            hints.append(caption(hint_id, hint, rect(10, 416, 620, 22) if ja else rect(125, 421, 500, 22),
                                 [1, .682, 0, .8] if ja else [.235, .882, .847, 1], 16))
            hints[-1]["properties"]["display"] = keyword("none")
            doc.bind(hint_id + ".visible", hint_id, "display", _sel(_eq(_s("summary.section"), detail), "block", "none"))
            return detail

        def button(route, key, hint, box, *, side=False, action=None, event=None, confirm=False):
            name = prefix + route
            glow = art(name + "-glow", "menu_blendbox2" if side else "menu_buttonback",
                       {**(rect(-40, -1, 220, 26) if ja and side else FULL), "opacity": number(0)})
            text = caption(name + "-label", key, rect(0, (box[3] - 16) / 2, box[2], 16), ink,
                           20 if side else 17 if not ja and route == "native" else 19, "right" if side else "center")
            states = doc.states(name, {
                state: [(glow["id"], "opacity", number(1 if hot else 0)),
                        (text["id"], "color", colour(white if hot else ink))]
                for state, hot in (("default", False), ("hover", True), ("focus", True), ("pressed", True), ("disabled", False))
            })
            detail = description(name, hint) if hint else None
            command = {"action": action} if action else {"event": event or "jk-setup-" + route}
            children = [glow, text]
            if side:
                # setup.menu sets the selected label white independently of mouseEnter's glow.
                page = {"video": "video", "more": "video2", "audio": "mix",
                        "game": "options", "defaults": "reset", "player": "player", "mods": "mods"}[route]
                selected = _s("jk." + page)
                if route != "defaults":
                    selected = _and(selected, _not(_s("jk.reset")))
                active = caption(name + "-selected", key, rect(0, (box[3] - 16) / 2, box[2], 16),
                                 white, 20, "right")
                active["properties"]["display"] = keyword("none")
                text["properties"]["display"] = keyword("block")
                doc.bind(name + ".selected", active["id"], "display", _sel(selected, "block", "none"))
                doc.bind(name + ".idle", text["id"], "display", _sel(selected, "none", "block"))
                children.append(active)
            control = {"role": "button", "label": "#str_" + str(key), "states": states, **command}
            if detail is not None:
                control["detail"] = detail
            (reset if confirm else nodes).append(group(name, rect(*box), children, control=control))

        x = (7, 170, 340, 502) if ja else (115, 245, 375, 505)
        y = 126 if ja else 115
        bank = 91211200 if ja else 90071200
        for route, key, slot, arena in (("new", start, 0, False), ("load", bar + 2, 1, False),
                                        ("play", bank, 0, True), ("profile", 91211309, 1, True),
                                        ("rules", bank + 2, 1, True)):
            if (not ja and route == "profile") or (ja and route == "rules"):
                continue
            destination = {"play": "new", "profile": "load"}.get(route, route)
            button(route, key, key + 1, (x[slot], y, 130, 24), event="jk-setup-" + destination)
            nodes[-1]["properties"]["display"] = keyword("none")
            doc.bind(prefix + route + ".scope", nodes[-1]["id"], "display",
                     _sel(_and(_not(_s("jk.paused")), _eq(_s("jk.arena"), arena)), "block", "none"))
        button("controls", bar + 4, bar + 5, (x[2], y, 130, 24))
        nodes[-1]["properties"]["display"] = keyword("block")
        doc.bind(prefix + "controls.scope", prefix + "controls", "display",
                 _sel(_s("jk.paused"), "none", "block"))
        nodes.extend([art(prefix + "current", "menu_buttonback", rect(x[3], y, 130, 24)),
                      caption(prefix + "setup", bar + 6, rect(x[3], y + 4, 130, 16), white)])
        button("back", 200018, 91210101 if ja else None, (59 if ja else 115, 444, 130, 24))
        if not ja:
            nodes[-1]["properties"]["display"] = keyword("none")
            doc.bind(prefix + "back.scope", prefix + "back", "display", _sel(_s("jk.paused"), "block", "none"))
        button("exit", bar + 8, bar + 9, (255 if ja else 115, 444, 130, 24))
        nodes[-1]["properties"]["display"] = keyword("block")
        doc.bind(prefix + "exit.scope", prefix + "exit", "display", _sel(_s("jk.paused"), "none", "block"))
        button("display", 229900, None, (31, 353, 210, 26) if ja else (250, 444, 152, 24), action="settingsDisplay")
        if not ja:
            button("player", 90071229, 90071230, (120, 173, 170, 30), side=True)
            nodes[-1]["properties"]["display"] = keyword("none")
            doc.bind(prefix + "player.scope", prefix + "player", "display", _sel(_s("jk.arena"), "block", "none"))
        sidebar = []
        mods = 91211229 if ja else 90071231
        for i, route, action in ((0, "video", None), (1, "more", None), (2, "audio", "jkMixer"),
                                 (3, "game", None), (4, "mods", "jkMods"), (5, "defaults", "jkDefaultsPage")):
            key = setup + (9 if i == 5 else i * 2 + 1)
            if ja:
                # The engine owns display modes and rollback, independently
                # of the renderer feature draft.
                button(route, (41098, 91210105, 229901, 200084, 200010, 989969)[i],
                       None, (31, 185 + 28 * i, 210, 26), side=True,
                       action=action)
                sidebar.append(nodes.pop())
                continue
            button(route, 90070180 if i == 3 else mods if i == 4 else key, setup + 8 if i == 4 else key + 1,
                   (120, 173 + 30 * i, 170, 30),
                   side=True, action=action)
            if not ja:
                # The Outcast arena inserts Player before Video.
                doc.bind(prefix + route + ".slot", prefix + route, "top",
                         _sel(_s("jk.arena"), (203 + 30 * i) * 1.5, (173 + 30 * i) * 1.5))
        # Keep the engine's accessibility and device-specific game options available.
        button("native", 41087 if ja else 200065, 200084, (430, 444, 188, 24) if ja else (407, 444, 208, 24), action="settingsGame")
        if ja:
            # Navigation sits above transparent page containers and below
            # confirmation dialogs. Keep the tab order within each group.
            navigation = [node for node in nodes if "control" in node]
            nodes = [node for node in nodes if "control" not in node]
        if ja:
            nodes.append(group(prefix + "background", {
                **rect(260, 185, 340, 225), "background-color": colour([0, 0, .6, .5]),
                "border-color": colour([0, 0, .6, 1]), "border-width": length(1.5),
                "box-sizing": keyword("border-box"), "pointer-events": keyword("none")}, []))
        else:
            nodes.append(art(prefix + "background", "menu_box1", rect(290, 171, 344, 250)))
            # menu_box1 is opaque. Draw the profile above it like the other setup pages.
            nodes.append(_outcast_player(doc, prefix, caption, rect, description))
        opener, driver = _driver_info(doc, prefix, ja, art, caption, rect, description)
        second = _more_video(doc, prefix, ja, art, caption, rect, description)
        second["children"].append(opener)
        video, confirm = _video_panel(doc, prefix, ja, art, caption, rect, description)
        game = _game_panel(doc, prefix, ja, caption, rect, description)
        arena_game = _game_panel(doc, prefix, ja, caption, rect, description, arena=True)
        sound = _sound_panel(doc, prefix, ja, art, caption, rect, description)
        nodes.extend([video, confirm, second, game, arena_game, sound])
        for page in (video, second, game, arena_game, sound):
            _setup_highlights(doc, page, ja, art, rect)
        nodes.append(_classic_mods(doc, prefix, ja, caption, rect))
        button("load-mod", mods + 1, mods + 2, (260, 384, 340, 24) if ja else (305, 391, 300, 20), action="jkModLoad")
        nodes[-1]["properties"]["display"] = keyword("none")
        doc.bind(prefix + "load-mod.visible", nodes[-1]["id"], "display",
                 _sel(_and(_s("jk.mods"), _not(_s("jk.reset"))), "block", "none"))
        if ja:
            doc.bind(prefix + "load-mod.height", nodes[-1]["id"], "height", _sel(_s("jk.arena"), 21, 36))
            reset[0]["properties"].update(rect(260, 185, 342, 227))
            reset.append(group(prefix + "reset-sp", {**rect(257, 182, 343, 228), "background-color": colour([0, 0, .6, .5]),
                                "border-width": length(4.5), "border-color": colour([1, 0, 0, 1]),
                                "box-sizing": keyword("border-box"), "pointer-events": keyword("none")}, []))
            for index, layer in enumerate(reset):
                layer["properties"]["display"] = keyword("none")
                doc.bind(layer["id"] + ".scope", layer["id"], "display",
                         _sel(_s("jk.arena"), "none" if index else "block", "block" if index else "none"))
        else:
            reset[0]["properties"]["image-color"] = colour([1, 1, 1, .5])
        for arena in ((False, True) if ja else (False,)):
            keys = (91210177, 91210179, 91210178, 91210162) if ja else (90070176, 90070184, 90070183, 90070160)
            slots = ((202, 230, 260, 320) if arena else (202, 230, 250, 286)) if ja else (191, 231, 251, 291)
            for i, key in enumerate(keys):
                box = rect(260, slots[i], 340, 20) if ja else rect(305, slots[i], 300, 20)
                line = caption(prefix + ("reset-mp" if arena else "reset") + str(i), key, box,
                               ink if arena else [1, 0, 0, 1] if ja else [1, 1, 0, 1], 17 if ja else 14)
                if ja:
                    line["properties"]["display"] = keyword("none")
                    doc.bind(line["id"] + ".scope", line["id"], "display",
                             _sel(_s("jk.arena"), "block" if arena else "none", "none" if arena else "block"))
                reset.append(line)
        button("no", bar + 105, 91210180 if ja else 90070186, (297, 364, 120, 24) if ja else (305, 386, 120, 32),
               event="jk-reset-no", confirm=True)
        button("yes", bar + 107, 91210181 if ja else 90070185, (443, 364, 120, 24) if ja else (467, 386, 120, 32),
               event="jk-reset-yes", confirm=True)
        doc.bind(prefix + "reset.visible", prefix + "reset", "display", _sel(_s("jk.reset"), "block", "none"))
        if ja:
            nodes.extend(navigation + sidebar)
            nodes.remove(confirm)
            nodes.append(confirm)
        nodes.append(group(prefix + "reset", {**FULL, "display": keyword("none")}, reset,
                           modal={"initialFocus": prefix + "no", "back": "jk-reset-no"}))
        nodes.append(driver)
        frame = group(prefix + "frame", {**absolute(top=0, width=960, height=720), "display": keyword("none"),
                                         "left": length(50, "%"),
                                         "margin-left": length(-480)}, nodes + hints)
        doc.bind(prefix + "visible", prefix + "frame", "display", _sel(visible, "block", "none"))
        background = academy_ui.sky if ja else classic_menu.outcast_sky
        pages.extend(classic_menu.wide_frame(doc, frame, visible, background))
        focus = [{"op": "focus", "control": prefix + "video"}]
        if not ja:
            focus.append({"op": "if", "condition": _s("jk.player"),
                          "then": [{"op": "focus", "control": prefix + "player"}]})
        for section in ("controls", "display", "game", "audio"):
            # The engine's Game subpage opens from Advanced. The Classic
            # Game Options control changes panels within this document.
            origin = "native" if section == "game" else section
            focus.append({"op": "if", "condition": _s("from_" + section),
                          "then": [{"op": "focus", "control": prefix + origin}]})
        doc.events["onActivate"].append({"op": "if", "condition": visible, "then": focus})
    pages.extend(video_warning(doc, _s("jk.defer"), _s("jk.defer"), setup=True))
    return pages
