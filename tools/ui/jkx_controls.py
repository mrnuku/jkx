"""Classic movement binding panels beneath the native labels, values and cursor."""
from __future__ import annotations

import build_retained_screens as ui
from remastered_hud_base import AND, NOT, HudDocument, S, num, op, play, sel, tr


def controls_document() -> dict:
    doc = HudDocument("jkx.classic_controls")
    academy = S(doc.boolean("academy"))
    multiplayer = S(doc.boolean("multiplayer"))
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

    def page(name, condition, layers, title, button, row):
        heading = (.549, .854, 1, 1) if name in ("jk3sp", "jk3mp") else (1, 1, 1, 1)
        layers.append(picture(name + "-title", "menu_blendbox", *title, additive=True, tint=heading))
        layers.append(picture(name + "-movement", "menu_buttonback2", *button, additive=True,
                              show=AND(op("==", focus, -1), NOT(waiting))))
        x, y, width, height = row
        index = focus
        if name == "jk3sp":
            # Jump and crouch use highlight12 and highlight13 after strafe.
            index = sel(op(">=", focus, 8), op("+", focus, 3), focus)
        highlight = name + "-highlight"
        layers.append(picture(highlight, "menu_blendbox", x, y, width, height, additive=True,
                              show=AND(op(">=", focus, 0), op("<", focus, 10))))
        top = op("+", y, op("*", index, height))
        doc.bind(highlight + ".top", highlight, "top", op("*", top, 100 / 480))
        doc.show(name, condition)
        groups.append(ui.group(name, {**ui.FULL, "display": ui.keyword("none")}, layers))

    # ui/ingamecontrols.menu. Leave Outcast's rotating saber halo stages
    # to the native material pass.
    page("jk2sp", AND(NOT(academy), NOT(multiplayer)), [
        picture("frame", "menu1", 0, 0, 640, 480),
        picture("saber", "menu3", 30, 0, 90, 480, additive=True, tint=(.8, .8, .8, 1)),
        picture("outcast", "menu4", 143, 12, 470, 93),
        picture("header", "menu_line", 125, 136, 500, 4),
        picture("jk2sp-box", "menu_box1", 300, 171, 300, 250),
    ], (150, 145, 450, 16), (120, 263, 170, 30), (305, 171, 300, 20))
    page("jk3sp", AND(academy, NOT(multiplayer)), [
        picture("center", "main_centerblue", 156, 154, 320, 240),
        picture("left-strip", "menu_side_text_b", 0, 0, 160, 480),
        picture("left-text", "menu_side_text", 0, 0, 160, 480),
        picture("right-strip", "menu_side_text_b", 480, 0, 160, 480),
        picture("right-text", "menu_side_text_right", 480, 0, 160, 480),
        picture("background", "main_background", 0, 0, 640, 480),
        picture("academy-logo", "jediacademy", 107, 8, 428, 112),
        picture("left-frame", "menu_boxes_left", 0, 50, 320, 160),
        picture("right-frame", "menu_boxes_right", 320, 50, 320, 160),
        *panel("jk3sp-box", 261, 186, 340, 225),
    ], (100, 164, 440, 16), (80, 185, 170, 24), (260, 190, 340, 14))

    # ui/jk2mp and ui/jamp ingame_controls.menu include the window border.
    # The movement rows activate highlight2 through highlight11.
    page("jk2mp", AND(NOT(academy), multiplayer), [
        picture("jk2mp-popup", "menu_box_ingame", 46, 41, 550, 335),
        picture("jk2mp-box", "menu_box1", 246, 82, 300, 250),
    ], (66, 46, 510, 28), (66, 204, 170, 30), (226, 102, 300, 20))
    page("jk3mp", AND(academy, multiplayer), [
        picture("jk3mp-popup", "menu_box_ingame", 46, 36, 550, 345),
        *panel("jk3mp-box", 257, 78, 320, 280),
    ], (66, 41, 510, 28), (66, 79, 185, 30), (266, 96, 300, 20))
    doc.on("onInit", *doc.joins)
    return doc.build(ui.group("controls-root", ui.FULL, groups))
