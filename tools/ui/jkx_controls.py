"""Classic pause, exit and binding panels beneath the native labels, values and cursor."""
from __future__ import annotations

import build_retained_screens as ui
from remastered_hud_base import AND, NOT, HudDocument, S, num, op, play, sel, tr


def controls_document() -> dict:
    doc = HudDocument("jkx.classic_controls")
    academy = S(doc.boolean("academy"))
    multiplayer = S(doc.boolean("multiplayer"))
    pause = S(doc.boolean("pause"))
    quit_phase = S(doc.number("quit"))
    quit_focus = S(doc.number("quitFocus", -1))
    about = S(doc.boolean("about"))
    vote = S(doc.boolean("vote"))
    vote_focus = S(doc.number("voteFocus", -1))
    siege = S(doc.boolean("siege"))
    group = S(doc.number("group"))
    focus = S(doc.number("focus"))
    waiting = S(doc.boolean("waiting"))
    groups = []

    def picture(name, image, x, y, width, height, *, additive=False, tint=(1, 1, 1, 1), show=None):
        props = ui.absolute(ui.length(x * 100 / 640, "%"), ui.length(y * 100 / 480, "%"),
                            ui.length(width * 100 / 640, "%"), ui.length(height * 100 / 480, "%"))
        props["image-color"] = ui.colour(list(tint))
        if additive:
            props["image-blend"] = ui.keyword("additive")
        if image:
            doc.bind(name + ".image", name, "image", S(doc.string(image, "_white")))
        if show is not None:
            props["display"] = ui.keyword("none")
            doc.show(name, show)
        if image in ("menu_side_text", "menu_side_text_right"):
            # Academy's side lettering scrolls at .025 repeats per second.
            props["image-offset-y"] = num(0)
            track = tr(name, "image-offset-y", [(0, num(0)), (40000, num(1))])
            doc.joins.append(play(doc.timeline(name + "-scroll", 40000, [track], iterations=0, essential=True)))
        return ui.picture(name, "_white", props, fit="fill")

    def panel(name, x, y, w, h):
        # Item_SetScreenCoords adds the item border before Window_Paint
        # insets the fill. Keep the four outlines one virtual pixel wide.
        border = (0, 0, .6, 1)
        return [
            picture(name + "-fill", None, x + 1, y + 1, w - 2, h - 2, tint=(0, 0, .6, .5)),
            picture(name + "-top", None, x, y, w, 1, tint=border),
            picture(name + "-bottom", None, x, y + h - 1, w, 1, tint=border),
            picture(name + "-left", None, x, y + 1, 1, h - 2, tint=border),
            picture(name + "-right", None, x + w - 1, y + 1, 1, h - 2, tint=border),
        ]

    # Group numbers and negative tab focus values are shared by all layouts.
    tabs = (("movement", -1), ("attack", -6), ("weapons", -7), ("force", -8),
            ("force2", -9), ("inventory", -10), ("quick", -11), ("other", -12), ("joy", -13))

    def sliders(name, layers, rows, x, sensitivity_y, threshold_y):
        # Item_Slider_Paint uses the label's right edge + 8. The PC campaign
        # thumb is level with the bar, while MP extends it two units each way.
        mp = name.endswith("mp")
        span = 96 if mp else 128
        visible = op("==", group, 8)
        for state, y, slot in (("sensitivity", sensitivity_y, 4 if name == "jk3sp" else 3),
                               ("threshold", threshold_y, 9)):
            active = op("==", focus, rows.index(slot))
            for image in ("slider", "sliderthumb"):
                node = f"{name}-{state}-{image}"
                thumb = image == "sliderthumb"
                top = y + (-2 if thumb else 0) if mp else y + 2
                layers.append(picture(node, image, x - 6 if thumb else x, top, 12 if thumb else span,
                                      20 if mp and thumb else 16, show=visible))
                if name.startswith("jk3"):
                    tint = [sel(active, 1, channel) for channel in (.615, .615, .956)] + [1]
                    doc.bind(node + ".tint", node, "image-color", tint)
                if thumb:
                    left = op("+", x - 6, op("*", S(doc.number(state)), span))
                    doc.bind(node + ".left", node, "left", op("*", left, 100 / 640))

    def section(name, condition, layers):
        doc.show(name, condition)
        groups.append(ui.group(name, {**ui.FULL, "display": ui.keyword("none")}, layers))

    def page(name, condition, layers, title, button, row, bindings, slider_layout):
        heading = (.549, .854, 1, 1) if name in ("jk3sp", "jk3mp") else (1, 1, 1, 1)
        layers.append(picture(name + "-title", "menu_blendbox", *title, additive=True, tint=heading))
        left, w, h = button
        x, y, width, height = row
        for number, (tab, key) in enumerate(tabs):
            if tab not in bindings:
                continue
            button_y, rows = bindings[tab]
            layers.append(picture(name + "-" + tab, "menu_buttonback2", left, button_y, w, h,
                                  additive=True, show=AND(op("==", focus, key), NOT(waiting))))

            # The mouseEnter scripts select numbered highlights. Preserve gaps
            # for blank rows and controls outside the active retail group.
            position = focus
            previous = 0
            for i, index in enumerate(rows):
                gap = index - previous - 1
                if gap:
                    position = op("+", position, sel(op(">=", focus, i), gap, 0) if i else gap)
                previous = index
            highlight = name + "-" + tab + "-highlight"
            layers.append(picture(highlight, "menu_blendbox", x, y, width, height, additive=True,
                                  show=AND(op("==", group, number), op(">=", focus, 0), op("<", focus, len(rows)))))
            top = op("+", y, op("*", position, height))
            doc.bind(highlight + ".top", highlight, "top", op("*", top, 100 / 480))
        sliders(name, layers, bindings["joy"][1], *slider_layout)
        section(name, AND(condition, NOT(pause)), layers)

    # ui/ingame.menu shares the campaign artwork with ingamecontrols.menu.
    # Keep the Academy side lettering on the same timeline between pages.
    outcast_sp = AND(NOT(academy), NOT(multiplayer))
    academy_sp = AND(academy, NOT(multiplayer))
    section("outcast-art", outcast_sp, [
        picture("frame", "menu1", 0, 0, 640, 480),
        picture("saber", "menu3", 30, 0, 90, 480, additive=True, tint=(.8, .8, .8, 1)),
        picture("outcast", "menu4", 143, 12, 470, 93),
        picture("header", "menu_line", 125, 136, 500, 4),
    ])
    section("academy-art", academy_sp, [
        picture("center", "main_centerblue", 156, 154, 320, 240),
        picture("left-strip", "menu_side_text_b", 0, 0, 160, 480),
        picture("left-text", "menu_side_text", 0, 0, 160, 480),
        picture("right-strip", "menu_side_text_b", 480, 0, 160, 480),
        picture("right-text", "menu_side_text_right", 480, 0, 160, 480),
        picture("background", "main_background", 0, 0, 640, 480),
        picture("academy-logo", "jediacademy", 107, 8, 428, 112),
        picture("left-frame", "menu_boxes_left", 0, 50, 320, 160),
        picture("right-frame", "menu_boxes_right", 320, 50, 320, 160),
    ])

    for name, condition, positions in (
        ("jk2sp-pause", outcast_sp, ((115, 115), (245, 115), (375, 115), (505, 115), (115, 444), (495, 444))),
        ("jk3sp-pause", academy_sp, ((7, 126), (170, 126), (340, 126), (502, 126), (255, 444), (455, 444))),
    ):
        section(name, AND(condition, pause), [
            picture(f"{name}-{i}", "menu_buttonback", x, y, 130, 24, additive=True,
                    show=AND(op("==", focus, i), op("==", quit_phase, 0)) if i == 4 else op("==", focus, i))
            for i, (x, y) in enumerate(positions)
        ])

    # ingamequit.menu keeps the toolbar and Resume. Both confirmations
    # leave the original choice as a non-interactive label above No and Yes.
    for name, condition, title, left, no, yes, y in (
        ("jk2sp-quit", outcast_sp, (150, 145, 450, 16), 275, 245, 375, 380),
        ("jk3sp-quit", academy_sp, (100, 164, 440, 16), 220, 78, 434, 384),
    ):
        layers = [picture(name + "-title", "menu_blendbox", *title, additive=True,
                          tint=(.549, .854, 1, 1) if name == "jk3sp-quit" else (1, 1, 1, 1))]
        for i, phase in enumerate((1, 1, 2, 2, 4, 4)):
            rect = (left, 210 + 70 * i, 200, 30) if i < 2 else (yes if i % 2 else no, y, 130, 24)
            layers.append(picture(f"{name}-{i}", "menu_buttonback", *rect, additive=True,
                                  show=AND(op("==", quit_phase, phase), op("==", quit_focus, i))))
        section(name, AND(condition, pause, op(">=", quit_phase, 1)), layers)

    # Arena ingame.menu is a single strip. Academy swaps Add Bot and
    # Profile, and Siege reuses those slots for chat and objectives.
    strip = [picture("arena-strip", "menu_top_mp", 0, 0, 640, 32, additive=True)]
    for i in range(9):
        action = i
        if i in (1, 2, 3):
            ordinary = (1, 3, 2)[i - 1]
            action = sel(academy, sel(siege, i + 8, ordinary), i)
        strip.append(picture(f"arena-pause-{i}", "menu_buttonback", 5 + i * 70, 0, 70, 32,
                             additive=True, show=op("==", focus, action)))
    section("arena-pause", AND(multiplayer, pause), strip)

    # ingame_about.menu and ingame_vote.menu inset their items by the
    # window border. Academy's About image extends beyond its hit region.
    for name, condition, width, host_width in (
        ("jk2mp-about", NOT(academy), 320, 300),
        ("jk3mp-about", academy, 500, 360),
    ):
        section(name, AND(condition, multiplayer, pause, about), [
            picture(name + "-box", "menu_box_ingame", 11, 41, width, 240),
            picture(name + "-host", "menu_blendbox", 21, 46, host_width, 20, additive=True),
        ])
    section("arena-vote", AND(multiplayer, pause, vote), [
        picture("arena-vote-box", "menu_box_ingame", 431, 41, 80, 68),
        picture("arena-vote-yes", "menu_buttonback", 433, 45, 76, 30, additive=True, show=op("==", vote_focus, 0)),
        picture("arena-vote-no", "menu_buttonback", 433, 75, 76, 30, additive=True, show=op("==", vote_focus, 1)),
    ])

    # Both ingame_leave.menu popups retain the strip and reuse the same
    # three highlights. Confirmation prompts have no mouseEnter handler.
    for name, condition, left, width in (
        ("jk2mp-leave", NOT(academy), 490, 140),
        ("jk3mp-leave", academy, 474, 156),
    ):
        layers = [picture(name + "-box", "menu_box_ingame", left, 40, width, 100)]
        for row in range(3):
            selection = op("+", row, op("*", op("+", quit_phase, -1), 3))
            show = op("==", quit_focus, selection)
            layers.append(picture(f"{name}-{row}", "menu_buttonback", left + 2, 45 + 30 * row,
                                  width - 4, 30, additive=True,
                                  show=AND(show, op("==", quit_phase, 1)) if row == 0 else show))
        section(name, AND(condition, multiplayer, pause, op(">=", quit_phase, 1)), layers)

    page("jk2sp", outcast_sp, [
        picture("jk2sp-box", "menu_box1", 300, 171, 300, 250),
    ], (150, 145, 450, 16), (120, 170, 30), (305, 171, 300, 20), {
        "movement": (263, range(1, 11)),
        "attack": (233, (1, 2, 3, 5, 7, 8, 9, 10, 12)),
        "weapons": (173, range(1, 13)),
        "force": (203, (1, 2, 3, 4, 5, 6, 7, 9, 10, 11)),
        "inventory": (293, (2, 3, 4, 5, 6, 8, 9, 10)),
        "quick": (323, (2, 4, 5, 6, 7)),
        "other": (383, (2, 3)),
        "joy": (353, (2, 3, 4, 5, 6, 8, 9, 10, 11)),
    }, (464, 211, 331))
    page("jk3sp", academy_sp, [
        *panel("jk3sp-box", 261, 186, 340, 225),
    ], (100, 164, 440, 16), (80, 170, 24), (260, 190, 340, 14), {
        "movement": (185, (1, 2, 3, 4, 5, 6, 7, 8, 12, 13)),
        "attack": (209, (1, 2, 3, 5, 9, 10, 11, 12)),
        "weapons": (233, range(1, 14)),
        "force": (257, range(1, 16)),
        "quick": (281, (1, 3, 4, 5, 6)),
        "other": (329, (1, 2, 4)),
        "joy": (305, (2, 3, 4, 6, 7, 8, 9, 11)),
    }, (442, 230, 300))

    # ui/jk2mp and ui/jamp ingame_controls.menu include the window border.
    # The movement rows activate highlight2 through highlight11.
    page("jk2mp", AND(NOT(academy), multiplayer), [
        picture("jk2mp-popup", "menu_box_ingame", 46, 41, 550, 335),
        picture("jk2mp-box", "menu_box1", 246, 82, 300, 250),
    ], (66, 46, 510, 28), (66, 170, 30), (226, 82, 300, 20), {
        "movement": (204, range(2, 12)),
        "attack": (174, (2, 3, 4, 6, 7, 8, 9, 11)),
        "weapons": (84, range(1, 13)),
        "force": (114, (2, 3, 4, 5, 7, 8, 9)),
        "force2": (144, range(2, 12)),
        "inventory": (234, (2, 3, 4, 5, 7, 8, 9)),
        "other": (294, (2, 3, 5, 6, 8, 9, 11)),
        "joy": (264, (2, 3, 4, 5, 8, 9, 10, 11)),
    }, (425, 122, 242))
    page("jk3mp", AND(academy, multiplayer), [
        picture("jk3mp-popup", "menu_box_ingame", 46, 36, 550, 345),
        *panel("jk3mp-box", 257, 78, 320, 280),
    ], (66, 41, 510, 28), (66, 185, 30), (266, 76, 300, 20), {
        "movement": (79, range(2, 12)),
        "attack": (109, (2, 3, 4, 6, 7, 8, 9, 10, 11, 12, 13)),
        "weapons": (139, range(1, 14)),
        "force": (169, (2, 3, 4, 5, 7, 8, 9)),
        "force2": (199, range(2, 12)),
        "other": (259, range(1, 15)),
        "joy": (229, (2, 3, 4, 5, 8, 9, 10, 11)),
    }, (425, 117, 237))
    doc.on("onInit", *doc.joins)
    return doc.build(ui.group("controls-root", ui.FULL, groups))
