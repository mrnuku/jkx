# Copyright (C) 2026 JKX
"""Disconnected main.menu and quit.menu for the four Jedi front ends."""
import build_retained_screens as ui
from academy import movie_window, projector, sky, wings
from classic_menu import canvas as menu_canvas, entrance
from labels import classic_button, classic_label
from panels import artwork, rect
from retained_jedi import ACADEMY_TITLE_ART, ARENA_EMBLEMS, _emblem, _logo_state
from remastered_hud_base import AND, NOT, S, op, sel
from ticks import _strip
from status_credits import roll
from remastered_hud_base import HudDocument


OUTCAST = [
    ("menu3", 30, 0, 90, 480), ("menu4", 143, 12, 470, 93),
    ("menu2", -425, -185, 1000, 1000), ("menu2b", -225, 15, 600, 600),
]
ARENA = [
    ("menu3", 15, 0, 60, 480), ("menu3r", 75, 0, 60, 480),
    ("menu4", 143, 12, 470, 93), ("menu2", -255, -50, 600, 600), ("menu2r", -195, 35, 600, 600),
    ("menu2b", -155, 50, 400, 400), ("menu2br", -95, 135, 400, 400),
]
QUIT = [
    ("main_centerblue", 156, 154, 320, 240), *ACADEMY_TITLE_ART[:3], ACADEMY_TITLE_ART[-1],
    ("menu_boxes_left", 0, 50, 320, 160), ("menu_boxes_right", 320, 50, 320, 160),
]


def show(doc, node, condition):
    ident = node["id"]
    node["properties"]["display"] = ui.keyword("none")
    doc.bind(ident + ".visible", ident, "display", sel(condition, "block", "none"))
    return node


def outcast_beam(name, box, red):
    # menu3 is opaque. menu3r adds the second saber over the starfield.
    colors = ("000000", "000000", "000000", "000000", "220301", "5a0700", "8f221d",
              "c7726f", "e5bcba", "e2b2b2", "bc5954", "81160e", "4b0601", "170200",
              "000000", "000000", "000000") if red else (
              "000002", "000002", "000002", "000201", "010042", "0c0da5", "5d5db3",
              "8888ae", "aaa9af", "a2a1af", "7d7daf", "494bb0", "010099", "000026",
              "000000", "000000", "000000")
    edge = {"fraction": 1}
    fill = ui.linear((0, 0), (edge, 0), [(i / 16, ui.rgb("#" + c)) for i, c in enumerate(colors)])
    quad = [(0, 0), (edge, 0), (edge, edge), (0, edge)]
    return ui.vector(name, {**rect(*box), "pointer-events": ui.keyword("none")},
                     [ui.path("beam", quad, fill=fill, **({"blend": "additive"} if red else {}))])


def backdrop(doc, ident, visible, title, mp, quit_page):
    academy = title == "jk3"
    layers = []
    if academy and not quit_page:
        movie = artwork(ident + "-movie", "", (200, 144, 256, 256))
        doc.bind(ident + ".movie", movie["id"], "image", sel(visible, "video/jk3/ja01.roq", ""))
        layers.append(movie_window(movie))
    art = (QUIT if quit_page else ACADEMY_TITLE_ART) if academy else (ARENA if mp else OUTCAST)
    for shader, *box in art:
        if academy and shader == "main_background":
            continue
        if academy and shader in ("main_leftwindow", "main_rightwindow"):
            if shader == "main_leftwindow":
                layers.append(wings(ident + "-wings"))
            continue
        if academy and shader in ("main_ring", "main_centerwindow"):
            layers.append(projector(doc, ident + "-" + shader, shader == "main_ring", visible))
            continue
        if shader in ("menu3", "menu3r"):
            layers.append(outcast_beam(ident + "-" + shader, box, shader == "menu3r"))
            continue
        if shader == "menu2b":
            frames = ARENA_EMBLEMS if mp else [(-122, 49, 398, 398)]
            for index, frame in enumerate(frames):
                layers.append(_emblem(doc, f"{ident}-logo{index}", visible, rect(*frame)))
        node = artwork(ident + "-" + shader, "", box)
        if shader in ("menu2b", "menu2br"):
            node["properties"]["image-color"] = ui.colour([.3, .3, .3, 1])
        doc.bind(node["id"] + ".source", node["id"], "image",
                 sel(visible, "q4-decl/" + title + "/controls/" + shader, ""))
        layers.append(node)
    if not academy:
        # Only the upper half of the 500 by 4 header_line has coverage.
        layers.append(ui.vector(ident + "-line", {**rect(125, 136, 500, 2), "pointer-events": ui.keyword("none")},
                                [ui.path("line", [(0, 0), (750, 0), (750, 3), (0, 3)],
                                         fill=ui.solid([0, .447, .792, .431]))]))
    elif mp and not quit_page:
        layers.append(classic_label(ident + "-heading", "#str_200002", (200, 120, 240, 24),
                                    21, (.695, .760, .861, 1)))
    return layers


def page(doc, variant, quit_page):
    title = variant[:3]
    mp = variant.endswith("mp")
    academy = title == "jk3"
    ident = variant + ("-quit" if quit_page else "-front")
    visible = AND(op("==", S("jedi.variant"), variant), S("jedi.leaving") if quit_page else NOT(S("jedi.leaving")))
    visible = AND(visible, NOT(S("jedi.credits")))
    layers = backdrop(doc, ident, visible, title, mp, quit_page)
    scenery = []
    if not academy:
        # Keep the emblem and flares aligned while controls enter or return.
        scenery.append(ui.group(ident + "-art", menu_canvas(clip=False), layers))
        layers = []
    tint = (1, .682, 0, 1) if academy else (.65, .65, 1, 1)
    bank = (91211200 if academy else 90071200) if mp else (91209400 if academy else 90069400)

    def button(route, key, box, side=False, size=None):
        name = ident + "-" + route
        side = academy and not quit_page and side
        glow = ((-20 if box[0] == 36 else -25 if box[0] == 441 else -40), -2, 210, 32) if side else (0, 0, *box[2:])
        # Both menu_buttonback textures are blue additive glows with dark edges.
        lights = [_strip(name + "-light", rect(*glow),
                         ("#000002", "#002863", "#012e72", "#012a6a", "#000002"),
                         ((0, 0), (.25, .89), (.5, 1), (.75, .91), (1, 0)))]
        return classic_button(doc, name, key, route, box, size or (22 if academy else 18), tint, highlights=lights)

    if quit_page:
        base = bank if mp else bank + 100
        keys = [f"#str_{base + i}" for i in ((17, 18, 19, 21) if mp else (0, 16, 5, 7))]
        layers.append(classic_label(ident + "-label", keys[0], (100, 164, 440, 16) if academy else (150, 145, 450, 16),
                                    18, (.549, .854, 1, 1) if academy else (1, 1, 1, 1)))
        layers.append(classic_label(ident + "-question", keys[1], (0, 250, 640, 20) if academy else (150, 270, 450, 20),
                                    24, (1, 1, 1, 1) if academy else (.433, .703, .722, 1)))
        layers.append(button("stay", keys[2], (59 if academy else 245, 444, 130, 24)))
        layers.append(button("confirm", keys[3], (454 if academy else 375, 444, 130, 24)))
        initial, back = "stay", "stay"
    else:
        new = "#str_91210900" if academy else "#str_90070900"
        initial, back = ("play" if mp else "newGame"), "escape"
        routes = [initial, ("profile" if academy else "rules") if mp else "loadGame", "controls", "settings"]
        keys = [f"#str_{bank}" if mp else new, "#str_91211309" if academy and mp else f"#str_{bank+2}",
                f"#str_{bank+4}", f"#str_{bank+6}"]
        boxes = [(36, 212, 130, 24), (36, 310, 130, 24), (441, 212, 160, 24) if mp else (456, 212, 130, 24),
                 (456, 310, 130, 24)] if academy else [(x, 115, 130, 24) for x in (115, 245, 375, 505)]
        for route, key, box in zip(routes, keys, boxes, strict=True):
            layers.append(button(route, key, box, side=True))
        if mp or not academy:
            hit = (200, 144, 256, 256) if academy else ((17, 221, 118, 141) if mp else (51, 284, 52, 60))
            # Retail's credits hot spot is transparent over the emblem or movie.
            name = ident + "-credits"
            states = doc.states(name, {state: [(name, "opacity", ui.number(1))]
                                       for state in ("default", "hover", "focus", "pressed", "disabled")})
            layers.append(ui.group(name, {**rect(*hit), "opacity": ui.number(1)}, control={
                "role": "button", "label": "#str_200012", "event": "credits", "states": states}))
        layers.append(button("exit", f"#str_{bank+8}", (255 if academy else 115, 444, 130, 24)))
        for action, key, x in (("title", "#str_989944" if academy else "#str_989945", 115),
                               ("mode", "#str_42000" if mp else "#str_200002", 325)):
            layers.append(show(doc, button(action, key, (x, 408, 200, 24), size=19), S("jedi." + action)))
    frame = ui.group(ident + "-canvas", menu_canvas(), layers)
    entrance(doc, frame, visible, ("onActivate", "jediQuit" if quit_page else "jediStay"))
    layout = [sky(ident + "-sky"), frame] if academy else [*scenery, frame]
    return show(doc, ui.group(ident, dict(ui.FULL), layout,
                              modal={"initialFocus": ident + "-" + initial, "back": back}), visible)


def credit_page(doc):
    # The two Outcast menus leave a placeholder below the header. Academy
    # multiplayer has a creditsMenu action but ships no corresponding page.
    active = S("jedi.credits")
    children = []
    for variant in ("jk2sp", "jk2mp", "jk3mp"):
        visible = AND(active, op("==", S("jedi.variant"), variant))
        ident = variant + "-authors"
        academy = variant.startswith("jk3")
        layers = backdrop(doc, ident, visible, variant[:3], variant.endswith("mp"), academy)
        heading = (100, 164, 440, 16) if academy else (150, 145, 450, 16)
        layers.append(classic_label(ident + "-heading", "#str_200012", heading, 18,
                                    (.549, .854, 1, 1) if academy else (1, 1, 1, 1)))
        layers.append(classic_button(doc, ident + "-back", "#str_230045", "creditsBack",
                                     (255, 444, 130, 24), 22 if academy else 18,
                                     (1, .682, 0, 1) if academy else (.65, .65, 1, 1)))
        children.append(show(doc, ui.group(ident, dict(ui.FULL), layers,
                                           modal={"initialFocus": ident + "-back", "back": "creditsBack"}), visible))
    academy = op("==", S("jedi.variant"), "jk3mp")
    box = {**rect(150, 184, 450, 240), "overflow": ui.keyword("hidden"), "pointer-events": ui.keyword("none")}
    doc.bind("credits.left", "credits-window", "left", sel(academy, 150, 225))
    doc.bind("credits.width", "credits-window", "width", sel(academy, 660, 675))
    children.append(ui.group("credits-window", box, [roll(doc)]))
    return show(doc, ui.group("credits-canvas", menu_canvas(clip=False), children), active)


def document():
    doc = HudDocument("jedi")
    _logo_state(doc)
    for name in ("active", "leaving", "title", "mode", "credits"):
        doc.state["jedi." + name] = {"type": "boolean", "initial": False}
    for name in ("variant", "route"):
        doc.state["jedi." + name] = {"type": "string", "initial": ""}
    doc.number("jedi.creditStart")
    doc.session("jediHome", "jediHome")
    for route in ("title", "mode", "newGame", "loadGame", "controls", "settings", "profile", "rules", "play",
                  "credits", "creditsBack", "exit", "escape", "stay", "confirm"):
        doc.events[route] = [{"op": "setState", "values": {"jedi.route": route}},
                             {"op": "action", "action": "jediHome"}]
    for event, leave in (("jediQuit", True), ("jediStay", False)):
        doc.events[event] = [{"op": "setState", "values": {"jedi.leaving": leave}}]
    # Only the nebula fills the viewport. Keep the title, beams, glows and
    # transparent credits hit boxes together in retail coordinates.
    nebula = ui.picture("outcast-space", "", {**ui.FULL, "pointer-events": ui.keyword("none")}, fit="fill")
    outcast = op("||", op("==", S("jedi.variant"), "jk2sp"), op("==", S("jedi.variant"), "jk2mp"))
    doc.bind("outcast.space", nebula["id"], "image", sel(outcast, "q4-decl/jk2/controls/menu1", ""))
    children = [show(doc, nebula, outcast)]
    children.extend(page(doc, variant, leave) for variant in ("jk2sp", "jk2mp", "jk3sp", "jk3mp")
                    for leave in (False, True))
    children.append(show(doc, sky("jk3mp-credits-sky"), AND(S("jedi.credits"), op("==", S("jedi.variant"), "jk3mp"))))
    children.append(credit_page(doc))
    root = ui.group("root", {**ui.FULL, "background-color": ui.colour([0, 0, 0, 1])}, children)
    return doc.build(root)
