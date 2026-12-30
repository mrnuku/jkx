# Copyright (C) 2026 JKX
"""Classic multiplayer.menu, rules.menu and quit.menu in the retained front end."""
from build_retained_screens import (FULL, absolute, colour, group, keyword, label, length,
                                    number, picture, track, transform, typeface)
from academy import header, movie_window, projector, sky, wings
from classic_menu import canvas as menu_canvas, dropdown, entrance, focus_states, highlight, outcast_sky
from retained_jedi import ACADEMY_TITLE_ART, classic_name_field, outcast_art, _logo_state, _creation
from retained_join_game import _and, _eq, _ne, _not, _or, _s, _sel
from retained_saves import PLACEHOLDER


def classic_play(doc, stock, returns):
    _logo_state(doc)
    for name in ("classic", "academy", "extended", "leaving"):
        doc.state["play."+name] = {"type": "boolean", "initial": False}
    for name in ("page", "pick", "selected", "stance"):
        doc.state["play."+name] = {"type": "number", "initial": -1}
    for name in ("command", "heading", "desc", "icon0", "icon1"):
        doc.state["play."+name] = {"type": "string", "initial": ""}
    for part, count in (("label", 39), ("row", 15), ("hint", 15), ("type", 6)):
        for i in range(count):
            doc.state[f"play.{part}{i}"] = {"type": "string", "initial": ""}
    doc.session("multiplayerPanel", "multiplayerPanel")
    academy = _s("play.academy")
    classic = _and(_s("play.classic"), _not(_s("play.extended")))
    visible = _and(classic, _not(_s("setup.open")))
    leaving = _s("play.leaving")
    page = _s("play.page")
    profile = _eq(page, 7)
    title = _eq(page, -2)
    landing = _and(title, _not(leaving))
    ring = _and(academy, landing)
    playing = _eq(page, -1)
    moves = _eq(page, 5)
    demos = _eq(page, 6)
    menu = _and(_not(ring), _and(_not(leaving), _not(moves)))
    panels = []
    hints = []

    def request(command, pick=-1):
        return [{"op": "setState", "values": {"play.command": command, "play.pick": pick}},
                {"op": "action", "action": "multiplayerPanel"}]

    def click(command, pick=-1):
        event = f"play-{command}-{pick+1}"
        doc.events[event] = request(command, pick)
        return event

    def caption(i):
        return _s(f"play.label{i}")

    def rect(x, y, w, h):
        return absolute(left=1.5*x, top=1.5*y, width=1.5*w, height=1.5*h)

    def geometry(name, jo, ja):
        for prop, a, b in zip(("left", "top", "width", "height"), jo, ja):
            if a != b:
                doc.bind(name+"."+prop, name, prop, _sel(academy, b*1.5, a*1.5))
        return rect(*jo)

    def put(node, when):
        node["properties"] = {**node["properties"], "display": keyword("none")}
        name = node["id"]
        doc.bind(name+".show", name, "display", _sel(when, "block", "none"))
        panels.append(node)

    def art(name, shader, bounds, when, game):
        ident = "play-"+name
        node = picture(ident, "", {**rect(*bounds), "pointer-events": keyword("none")}, fit="fill")
        source = f"q4-decl/{game}/controls/{shader}"
        doc.bind(ident+".source", ident, "image", _sel(_and(visible, when), source, ""))
        put(node, when)

    for node in stock:
        node["properties"] = {"display": keyword("block"), **node["properties"]}
        doc.bind(node["id"]+".stock", node["id"], "display", _sel(visible, "none", "block"))
    outcast = _not(academy)
    put(group("play-outcast", {**FULL, "pointer-events": keyword("none")},
              outcast_art(doc, "play", _and(visible, outcast), mp=True)), outcast)
    art("menu_blendbox", "menu_blendbox", (150, 145, 450, 16), _and(outcast, _not(landing)), "jk2")

    # The arena title uses the same movie and ring as campaign main.menu.
    # Clearing the source releases the decoder when Play replaces this page.
    movie = picture("arena-intro", "", {**rect(200, 144, 256, 256), "pointer-events": keyword("none")}, fit="fill")
    doc.bind("arena-intro.movie", "arena-intro", "image", _sel(_and(visible, ring), "video/jk3/ja01.roq", ""))
    put(movie_window(movie), ring)
    for shader, x, y, w, h in ACADEMY_TITLE_ART:
        if shader in ("main_ring", "main_centerwindow"):
            put(projector(doc, "play-front-" + shader, shader == "main_ring"), ring)
        elif shader == "main_leftwindow":
            put(wings("play-front-wings"), ring)
        elif shader not in ("main_rightwindow", "main_background"):
            art("front-"+shader, shader, (x, y, w, h), ring, "jk3")
    frame = _and(academy, _not(ring))
    for shader, box in (("main_centerblue", (156, 154, 320, 240)), ("menu_side_text", (0, 0, 160, 480)),
                        ("menu_side_text_right", (480, 0, 160, 480)), ("jediacademy", (107, 8, 428, 112))):
        art(shader, shader, box, _and(frame, _not(moves)) if shader == "jediacademy" else frame, "jk3")
    put(header("play-rail"), _and(frame, _not(moves)))
    art("heading-glow", "menu_buttonback", (150, 162, 340, 20), _and(academy, playing), "jk3")


    def ink(name, value, props, size=17, tint=(1, 1, 1, 1), align="center"):
        node = label(name, PLACEHOLDER, {**props, **typeface("profont", size, size+4, list(tint)),
                     "display": keyword("block"), "text-align": keyword(align), "pointer-events": keyword("none"),
                     "white-space": keyword("nowrap"), "overflow": keyword("hidden"), "text-overflow": keyword("ellipsis")})
        doc.bind(name+".text", name, "text", value)
        return node

    def button(tag, value, event, jo, ja, when, hint=None, size=18, selected=None, align="center", halo=None, echo=None):
        ident = "play-"+tag
        glow = picture(ident+"-glow", "", {**(halo or FULL), "opacity": number(0), "pointer-events": keyword("none")}, fit="fill")
        doc.bind(ident+".art", glow["id"], "image", _sel(_and(visible, when), _sel(academy,
                 "q4-decl/jk3/controls/menu_buttonback", "q4-decl/jk2/controls/menu_buttonback"), ""))
        prompt = ink(ident+"-ink", value, absolute(left=0, right=0, top=max(0, min(jo[3], ja[3])*.75-size/2-2),
                     bottom=0), size, align=align)
        tint = [_sel(academy, a, b) for a, b in zip((1, .682, 0, 1), (.65, .65, 1, 1))]
        if selected:
            tint = [_sel(selected, 1, c) for c in tint]
        doc.bind(ident+".ink", prompt["id"], "color", tint)
        layers = [glow, prompt]
        if echo:
            # Academy deliberately kept the campaign New/Load captions
            # underneath Play/Profile in ui/jamp/main.menu.
            text, box = echo
            shadow = ink(ident+"-echo", text, rect(*box), 14, (.02, 0, .33, 1))
            shadow["properties"]["opacity"] = number(0)
            layers.append(shadow)
        styles = {}
        for mode in ("default", "disabled", "hover", "focus", "pressed"):
            opacity = number(0 if mode in ("default", "disabled") else 1)
            styles[mode] = [(layer["id"], "opacity", opacity) for layer in layers if layer is not prompt]
        states = doc.states(ident, styles)
        control = {"role": "button", "label": PLACEHOLDER, "states": states, "event": event}
        if hint:
            control["detail"] = 100+len(hints)
            hints.append(hint)
        put(group(ident, geometry(ident, jo, ja), layers, control=control), when)

    for action in ("multiplayerSetup", "multiplayerJoin", "multiplayerCreate", "multiplayerDemos", "back"):
        doc.events["play."+action] = [{"op": "action", "action": action}]
    doc.events["playView"] = [{"op": "setState", "values": {"play.extended": True}}, {"op": "focus", "control": "join"}]
    doc.events["playBack"] = [{"op": "if", "condition": title, "then": doc.events["play.back"],
                               "else": [{"op": "if", "condition": playing, "then": request("title"),
                               "else": [{"op": "if", "condition": _or(_eq(page, 0), demos), "then": request("play"),
                                         "else": request("rules")}]}]}]
    # player.menu and the Outcast Rules root return to main.menu. Academy
    # Rules and both demo browsers are children of multiplayer.menu.
    doc.events["playBack"] = [{"op":"if", "condition":_or(profile, _and(outcast, _eq(page, 0))), "then":request("return"),
                               "else":doc.events["playBack"]}]
    doc.events["onBack"] = [{"op": "if", "condition": _and(_s("play.classic"), _not(_s("setup.open"))),
        "then": [{"op": "if", "condition": _s("play.extended"),
                  "then": [{"op": "setState", "values": {"play.extended": False}}, {"op": "focus", "control": "play-view"}],
                  "else": [{"op": "call", "event": "playBack"}]}], "else": doc.events["onBack"]}]
    put(label("arena-title", "#str_200002", {**rect(200, 120, 240, 24),
              **typeface("profont", 21, 36, [.695, .760, .861, 1]), "text-align": keyword("center"),
              "pointer-events": keyword("none")}), ring)
    for tag, idx, action, box, dx, under, shadow in (
        ("play", 0, click("play"), (36,212,130,24), -20, "#str_91210900", (0,-18,130,24)),
        ("profile", 33, "play.multiplayerSetup", (36,310,130,24), -20, "#str_91209402", (0,-17,130,24)),
        ("controls", 4, click("controls"), (441,212,160,24), -25, caption(4), (7,-18,146,24)),
        ("setup", 6, click("settings"), (456,310,130,24), -40, caption(6), (0,-18,130,24)),
    ):
        button("front-"+tag, caption(idx), action, box, box, ring, caption(idx+1), 22,
               halo=rect(dx,-2,210,32), echo=(under, shadow))
    button("home", caption(0), click("play"), (115,115,130,24), (7,126,130,24), menu, caption(1))
    button("profile", caption(33), "play.multiplayerSetup", (245,115,130,24), (170,126,130,24),
           _and(academy, menu), caption(34))
    button("controls", caption(4), click("controls"), (375,115,130,24), (340,126,130,24), menu, caption(5))
    button("settings", caption(6), click("settings"), (505,115,130,24), (502,126,130,24), menu, caption(7))
    button("rules", caption(2), click("rules"), (245,115,130,24), (225,331,190,36),
           _and(menu, _or(outcast, playing)), caption(3))
    put(ink("play-heading", _sel(playing, caption(10), _sel(demos, caption(36), _s("play.heading"))),
            geometry("play-heading", (150,145,450,16), (100,164,440,16)), 18), _and(menu, _and(_not(landing), _not(profile))))
    button("solo", caption(24), click("solo"), (225,191,190,36), (225,191,190,36), _and(academy, playing), caption(32))
    for i, (tag, action) in enumerate((("join", "multiplayerJoin"), ("create", "multiplayerCreate"), ("demos", "multiplayerDemos"))):
        button(tag, caption(11+i*2), click("demos") if tag == "demos" else "play."+action, (275,210+60*i,200,30), (225,226+35*i,190,36),
               playing, caption(12+i*2), 20)
    button("view", "#str_234133", "playView", (505,444,130,24), (454,444,130,24), playing)
    button("back", caption(23), "playBack", (245,444,130,24), (59,444,130,24), _and(_not(title), _not(leaving)))
    button("exit", caption(8), click("exit"), (115,444,130,24), (255,444,130,24), _not(leaving), caption(9))

    # demo.menu borrows Play's frame, not the extended browser's table.
    # Native library pages hold 64 entries. The original 20-unit row pitch
    # determines how many can be seen in each game's scrolling window.
    doc.state["play.demoUntil"] = {"type": "number", "initial": 0}
    for field in ("count", "first", "selected", "pick"):
        doc.state["demos."+field] = {"type": "number", "initial": -1 if field in ("selected", "pick") else 0}
    for field in ("error", "status"):
        doc.state["demos."+field] = {"type": "string", "initial": ""}
    doc.state["demos.canPlay"] = {"type": "boolean", "initial": False}
    art("demo-box", "menu_box1", (190,171,370,220), _and(outcast, demos), "jk2")
    art("demo-band", "menu_blendbox", (100,164,440,16), _and(academy, demos), "jk3")
    rows = []
    first = _s("demos.first")
    count = _s("demos.count")
    for i in range(64):
        ident = f"play-recording{i}"
        name = f"demos.row{i}.name"
        doc.state[name] = {"type": "string", "initial": ""}
        index = {"op": "+", "args": [first, i]}
        selected = _eq(_s("demos.selected"), index)
        prompt = ink(ident+"-text", _s(name), absolute(left=5, top=3, right=5, bottom=0), 17, align="left")
        states = doc.states(ident, {mode: [(prompt["id"], "color", colour(list(tint)))] for mode, tint in (
            ("default", (.8,.8,1,1)), ("disabled", (.5,.5,.5,1)), ("hover", (1,1,1,1)),
            ("focus", (1,1,1,1)), ("pressed", (1,.682,0,1)))})
        control = {"role": "button", "event": click("recording", i), "states": states, "label": PLACEHOLDER}
        rows.append(group(ident, {"position": keyword("relative"), "width": length(100, "%"),
                         "height": length(30), "display": keyword("block"),
                         "background-color": colour([.3,.3,.85,0])}, [prompt], control=control))
        doc.bind(ident+".show", ident, "display", _sel({"op": "<", "args": [index, count]}, "block", "none"))
        doc.bind(ident+".selected", ident, "background-color", [.3,.3,.85,_sel(selected,.65,0)])
    listing = group("play-recordings", {**geometry("play-recordings", (190,171,370,220), (40,183,560,200)),
                    "background-color": colour([0,0,.6,.5]), "border-color": colour([0,0,.6,1]),
                    "box-sizing": keyword("border-box"), "border-width": length(1.5), "overflow": keyword("auto")}, rows)
    put(listing, demos)
    put(ink("play-no-recordings", "#str_231114", geometry("play-no-recordings", (192,255,366,36), (42,253,556,36))),
        _and(demos, _eq(count, 0)))
    button("demo-play", caption(37), click("playRecording"), (300,398,150,30), (245,390,150,30), demos, caption(38), 20)
    doc.bind("play-demo-play.canPlay", "play-demo-play", "enabled", _s("demos.canPlay"))
    button("newer", "#str_231116", click("newer"), (155,398,140,30), (85,390,145,30),
           _and(demos, {"op": ">", "args": [first, 0]}))
    button("older", "#str_231117", click("older"), (455,398,140,30), (410,390,145,30),
           _and(demos, {"op": "<", "args": [{"op": "+", "args": [first, 64]}, count]}))
    doc.events["pagedOlder"] = [{"op": "focus", "control": "play-recording0"}]
    doc.events["pagedNewer"] = [{"op": "focus", "control": "play-recording63"}]
    demo_status = _and(demos, _or(_ne(_s("demos.error"), ""), _and(_not(_s("demos.canPlay")), _ne(count, 0))))
    put(ink("play-recording-error", _sel(_ne(_s("demos.error"), ""), _s("demos.error"), _s("demos.status")),
            geometry("play-recording-error", (130,425,490,18), (20,423,600,18)), 15),
        demo_status)

    for field in ("body", "anim", "skin", "typesTitle", "movesTitle"):
        doc.state["play."+field] = {"type": "string", "initial": ""}
    for i in range(3):
        doc.state[f"play.tint{i}"] = {"type": "number", "initial": 1}
    doc.state["play.deadline"] = {"type": "number", "initial": 0}
    art("moves-heading-band", "menu_blendbox", (100, 5, 440, 24), moves, "jk3")
    put(ink("play-moves-title", _s("play.heading"), rect(100, 5, 440, 24), 21), moves)
    for tag, box in (("types", (25, 47, 255, 23)), ("moves", (26, 110, 253, 23))):
        put(group("play-"+tag+"-band", {**rect(*box), "background-color": colour([.66, .66, 1, .25])},
                  [ink("play-"+tag+"-caption", _s("play."+tag+"Title"), absolute(left=0, right=0, top=5,
                         bottom=0), 18)]), moves)
    for tag, box in (("types", (24, 68, 255, 30)), ("character", (285, 38, 330, 370))):
        put(group("play-"+tag+"-frame", {**rect(*box), "box-sizing": keyword("border-box"),
                  "border-color": colour([.66, .66, 1, 1]), "border-width": length(1.5),
                  "pointer-events": keyword("none")}, []), moves)
    demo = {"id": "play-character", "type": "model",
            "properties": {**rect(295, -30, 300, 340), "pointer-events": keyword("none")},
            "scene": {"parts": [{"model": _s("play.body"), "skin": _s("play.skin"),
                                 "anim": _s("play.anim"), "animClass": _s("play.body")}],
                      "tint": [_s(f"play.tint{i}") for i in range(3)], "rotationSpeed": 50,
                      "rotation": [0, 180, 0], "fov": 50, "origin": [0, 0, -17.5],
                      "camera": [-20 / .268, 0, 0],
                      "lights": [{"origin": [-64, -48, 48], "colour": [.85, .85, .85]},
                                 {"origin": [-40, 72, 80], "colour": [.65, .65, .65]}]}}
    put(demo, _and(moves, _ne(_s("play.body"), "")))
    for i in range(5):
        button(f"chapter{i}", _s(f"play.row{i}"), click("select", i), (275,210+i*40,200,30), (225,190+i*40,190,40),
               _and(_eq(page, 0), _ne(_s(f"play.row{i}"), "")), _s(f"play.hint{i}"))
    for chapter, count, jo_pitch, ja_pitch in ((1,7,30,30), (2,15,15,15), (3,13,15,15), (4,9,30,20), (5,12,20,20)):
        current = _eq(page, chapter)
        for i in range(count):
            jo = (120,173+i*jo_pitch,170,jo_pitch)
            ja = (40,185+i*ja_pitch,170,ja_pitch) if chapter != 5 else (25,130+i*20,253,20)
            button(f"rule{chapter}-{i}", _s(f"play.row{i}"), click("select", i), jo, ja,
                   _and(current, _ne(_s(f"play.row{i}"), "")), _s(f"play.hint{i}"), 15,
                   _eq(_s("play.selected"), i), "right" if chapter != 5 else "left")
        if chapter == 1:
            jo, ja = (305,171,290,250), (235,187,360,225)
        elif chapter == 5:
            jo = ja = (295,300,320,90)
        else:
            jo, ja = (305,210,290,211), (235,254,360,148)
        ident = f"play-description{chapter}"
        body = ink(ident+"-text", _s("play.desc"), {"position": keyword("relative"), "width": length(100, "%")},
                   16, (.549,.854,1,1), "left")
        body["properties"].update({"white-space": keyword("normal"), "overflow": keyword("visible")})
        body["properties"].pop("text-overflow")
        put(group(ident, {**geometry(ident, jo, ja), "overflow": keyword("auto"),
                          "background-color": colour([0, 0, .35, .9])}, [body]), current)
    def choice(name, key, box, action, entries, value, show, hint=None):
        def caption(ident, label_key, bounds, color, size, align):
            return label(ident, "#str_" + str(label_key), {**bounds, **typeface("profont", size, 24, color),
                         "text-align": keyword("center"), "white-space": keyword("nowrap"),
                         "overflow": keyword("hidden"), "pointer-events": keyword("none")})
        light = highlight(name + "-light", {**FULL, "opacity": number(0)})
        children = [light]
        control = dropdown(doc, "play-panel", name, action, [(entry, i) for i, entry in enumerate(entries)],
                           _s(value), children, caption, bounds=(2, box[2] - 22))
        control.update(label=key, states=focus_states(doc, name, children[1], [.4, .94, 1, 1], light=light["id"]))
        if hint:
            control["detail"] = 100 + len(hints)
            hints.append(hint)
        put(group(name, rect(*box), children, control=control), show)

    choice("play-stance", PLACEHOLDER, (25, 77, 255, 20), "jkMoveStyle",
           [_s(f"play.type{i}") for i in range(6)], "play.stance", moves)
    for i in range(2):
        name = f"play.icon{i}"
        ident = f"play-icon{i}"
        icon = picture(ident, "", {**rect(0,0,0,0), "pointer-events": keyword("none")}, fit="fill")
        for axis, prop in zip("XYWH", ("left", "top", "width", "height")):
            doc.state[name+axis] = {"type": "number", "initial": 0}
            doc.bind(ident+"."+prop, ident, prop, {"op":"*", "args":[1.5, _s(name+axis)]})
        doc.bind(ident+".art", ident, "image", _sel(visible, _s(name), ""))
        put(icon, _and(_not(title), _and(_not(profile), _and(_not(playing), _not(demos)))))

    # ui/jamp/player.menu occupies the Academy frame between its tab bars.
    from retained_create_server import text_row

    def profile_event(action, option=0):
        name = f"roster-{action}-{option+1}"
        doc.events[name] = [{"op":"setState", "values":{"jk.action":action, "jk.option":option}},
                            *request("profile")]
        return name

    def profile_image(name, source, props, show):
        doc.bind(name+".source", name, "image", _sel(_and(visible, show), source, ""))
        return picture(name, "", {**props, "pointer-events":keyword("none")}, fit="fill")

    doc.state["jk.playerName"] = {"type":"string", "initial":""}
    doc.state["jk.teamText"] = {"type":"string", "initial":""}
    for item in ("stage", "headMark", "teamSkin", "row", "rowMax"):
        doc.state["jk."+item] = {"type":"number", "initial":0}
    roster = _and(profile, _and(_eq(_s("jk.stage"), 0), _not(leaving)))
    field = text_row(doc, "roster-name", "#str_91208001", 450, 94, "jk.playerName",
                     profile_event("name"), 23, 42, color_escapes=True)
    field["properties"].update(rect(15, 163, 300, 28))
    classic_name_field(field, 18, [.615, .615, .956, 1])
    put(field, roster)
    for name, key, box in (("model",91208003,(190,181,260,20)), ("custom",91208007,(425,247,200,26)),
                           ("skin",91208004,(50,204,120,20))):
        put(label("roster-"+name+"-title","#str_"+str(key),{**rect(*box),**typeface("profont",19,25,
                  [.615,.615,.956,1] if name=="skin" else [.549,.854,1,1]),"pointer-events":keyword("none"),
                  "text-align":keyword("left" if name=="skin" else "center")}), roster)
    choice("play-skin", "#str_91208004", (165,204,160,20), "jkTeamSkin",
           ["#str_91208037", "#str_91208038", "#str_91208039"], "jk.teamSkin", roster, "#str_91208005")
    put(group("roster-frame",{**rect(30,224,404,194), "background-color":colour([0,0,0,1]),
              "border-color":colour([.5,.5,.5,1]), "border-width":length(1.5),
              "box-sizing":keyword("border-box"),"pointer-events":keyword("none")},[]),roster)

    def tile(name, box, source, key, command, condition, selected=None):
        art = profile_image(name+"-image", source, FULL, condition)
        art["properties"]["opacity"] = number(1)
        contents = [art]
        if selected is not None:
            contents.append(group(name+"-selected", {**FULL, "display":keyword("none"),
                                  "border-width":length(3),"border-color":colour([1,.682,0,1]),
                                  "pointer-events":keyword("none"),"box-sizing":keyword("border-box")},[]))
            doc.bind(name+".mark",name+"-selected","display",_sel(selected,"block","none"))
        states = doc.states(name, {mode:[(name, "border-color", colour([1,0,0,1] if hot else [0,0,0,0])),
                                        (art["id"], "opacity", number(1 if hot or name!="roster-custom" else .5))]
                                 for mode,hot in (("default",False),("disabled",False),("hover",True),
                                                  ("focus",True),("pressed",True))})
        put(group(name, {**rect(*box), "border-width":length(1.5), "border-color":colour([0,0,0,0]),
                         "box-sizing":keyword("border-box")},contents,
                  control={"role":"button","label":key,"event":command,"states":states,
                           "detail":100+len(hints)}),condition)
        hints.append(key)

    for i in range(18):
        key = f"jk.head{i}"
        doc.state[key] = {"type":"string","initial":""}
        tile(f"roster-cell{i}", (31+64*(i%6),225+64*(i//6),64,64),_s(key),"#str_91208006",
             profile_event("head",i),_and(roster,_ne(_s(key),"")),_eq(_s("jk.headMark"),i))
    tile("roster-custom",(480,280,96,96),"q4-decl/jk3/hud/player/custom_mp_default","#str_91208008",
         profile_event("custom"),roster)
    for delta, pos, direction in ((-1,225,"up"),(1,401,"down")):
        tile("roster-"+direction,(417,pos,16,16),"q4-decl/jk3/controls/scrollbar_arrow_"+("up_a" if delta < 0 else "dwn_a"),
             "#str_91208006",profile_event("scrollHeads",delta),roster)
        doc.bind("roster-" + direction + ".enabled", "roster-" + direction, "enabled",
                 {"op": ">" if delta < 0 else "<", "args": [_s("jk.row"), 0 if delta < 0 else _s("jk.rowMax")]})
    for name, leaf, y, height in (("rail","scrollbar",241,160),("thumb","scrollbar_thumb",241,16)):
        put(profile_image("roster-"+name, "q4-decl/jk3/controls/"+leaf,rect(417,y,16,height),roster),roster)
    doc.bind("roster-thumb.top","roster-thumb","top",_s("jk.thumbY"))
    doc.state["jk.thumbY"]={"type":"number","initial":361.5}
    button("apply-profile","#str_91208028",profile_event("next"),(455,444,130,24),(455,444,130,24),roster,"#str_91208010")

    def editor_tabs(game, prefix, show):
        controls = []
        for tag, idx, left, event in (("play",0,7,click("play")),("profile",33,170,"play.multiplayerSetup"),
                                      ("controls",4,340,click("controls")),("setup",6,502,click("settings")),
                                      ("exit",8,255,click("exit"))):
            if prefix == "jaden" and tag == "exit":
                continue
            box = (59 if tag == "exit" else left, 444 if tag == "exit" else 16, 130, 24)
            button(prefix+"-"+tag,caption(idx),event,box,box,show,caption(idx+1))
            controls.append(panels.pop())
        return controls

    doc.events["jk-back"] = list(doc.events[profile_event("roster")])
    editors = _creation(doc, rect, profile_image, editor_tabs, arena=True)

    quit_nodes = []
    for tag, idx, jo, ja in (("stay", 19, (245,444,130,24), (59,444,130,24)),
                             ("confirm", 21, (375,444,130,24), (454,444,130,24))):
        button(tag, caption(idx), click(tag), jo, ja, leaving, caption(idx+1))
        quit_nodes.append(panels.pop())
    quit_nodes.append(ink("play-leave", caption(17), geometry("play-leave", (150,145,450,16), (100,164,440,16)), 18))
    quit_nodes.append(ink("play-question", caption(18), geometry("play-question", (150,270,450,20), (95,250,450,20)), 22))
    put(group("play-quit", dict(FULL), quit_nodes, modal={"initialFocus": "play-stay", "back": "play-stay-0"}), leaving)
    for i, hint in enumerate(hints):
        name = f"play-tip{i}"
        put(ink(name, hint, geometry(name, (126,418,506,22), (10,424,620,20)), 15, (.549,.854,1,1)),
            _and(_not(demo_status), _eq(_s("summary.section"), 100+i)))

    home = [{"op": "if", "condition": title, "then": [
        {"op": "if", "condition": academy, "then": [{"op":"focus", "control":"play-front-play"}],
         "else": [{"op":"focus", "control":"play-home"}]}],
         "else": [{"op":"if", "condition": playing, "then": [{"op":"focus", "control":"play-join"}]}]}]
    home.append({"op": "if", "condition": demos, "then": [
        {"op": "if", "condition": _eq(_s("demos.count"), 0), "then": [{"op": "focus", "control": "play-back"}],
         "else": [{"op": "focus", "control": "play-recording0"}]}]})
    for index, target in enumerate(("chapter0", "rule1-0", "rule2-0", "rule3-0", "rule4-0", "stance")):
        home.append({"op": "if", "condition": _eq(page, index),
                     "then": [{"op": "focus", "control": "play-" + target}]})
    doc.events["jkPlayShow"] = list(home)
    for ident in ("join", "create", "demos"):
        home.append({"op":"if", "condition":_s("from_"+ident), "then":[{"op":"focus", "control":"play-"+ident}]})
    doc.events["jkRosterShow"] = [
        {"op": "if", "condition": roster, "then": [{"op": "focus", "control": "roster-custom"}]}]
    home.extend(doc.events["jkRosterShow"])
    doc.events["onActivate"] = doc.events["onActivate"][:2] + [
        {"op":"if", "condition":classic, "then":home, "else":doc.events["onActivate"][2:]}]
    doc.events["setupClose"][-1] = {"op":"if", "condition":classic,
                                    "then":[{"op":"if", "condition":academy,
                                             "then":[{"op":"focus", "control":"play-profile"}],
                                             "else":[{"op":"focus", "control":"play-settings"}]}],
                                    "else":doc.events["setupClose"][-1:]}
    # Profile panels need the viewport, while their controls retain the original canvas.
    # Bring the four main.menu commands into the top bar on multiplayer.menu.
    # Their final rectangles are also used by the Outcast layout bindings.
    tracks = []
    destinations = {"play-home": (36, 212, 7), "play-profile": (36, 310, 170),
                    "play-controls": (441, 212, 340), "play-settings": (456, 310, 502)}
    for item in panels:
        if item["id"] in destinations:
            x, y, end = destinations[item["id"]]
            item["properties"]["transform"] = transform()
            tracks.append({**track(item["id"], "transform", [
                (0, transform((x - end) * 1.5, (y - 126) * 1.5)), (500, transform())]), "fixedStart": True, "paintSteps": 25})
    doc.timelines.add("arenaNavigation", 500, tracks)
    doc.events["onActivate"].append({"op": "if",
        "condition": _and(_and(visible, academy), _and(playing, _not(_s("motion_reduced")))),
        "then": [{"op": "playTimeline", "timeline": "arenaNavigation"}]})
    panel = group("play-panel", menu_canvas(clip=False), panels)
    backgrounds = []
    for name, show, factory in (("jk2-play-sky", outcast, outcast_sky), ("jk3-play-sky", academy, sky)):
        background = factory(name)
        background["properties"]["display"] = keyword("none")
        doc.bind(name + ".show", name, "display", _sel(show, "block", "none"))
        backgrounds.append(background)
    entrance(doc, panel, visible, ("onActivate", "jkPlayShow", "jkRosterShow"))
    screen = group("play-screen", {**FULL, "display": keyword("none"), "background-color": colour([0,0,0,1])},
                   backgrounds + [panel] + editors)
    doc.bind("play-screen.show", "play-screen", "display", _sel(visible, "block", "none"))
    return screen
