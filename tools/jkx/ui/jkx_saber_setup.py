# Copyright (C) 2026 JKX
"""Academy multiplayer saber popup with original animated materials and retained text beneath native models."""
from __future__ import annotations

import build_retained_screens as ui
from remastered_hud_base import HudDocument, NOT, S, op


def saber_setup_document() -> dict:
    from jkx_controls import _campaign_labels

    doc = HudDocument("jkx.saber_setup")

    def picture(name, x, y, width, height, image=None, color=(1, 1, 1, 1)):
        # Match the MP pointer and preview's independent 640x480 axis scaling.
        props = ui.absolute(ui.length(x * 100 / 640, "%"), ui.length(y * 100 / 480, "%"),
                            ui.length(width * 100 / 640, "%"), ui.length(height * 100 / 480, "%"))
        props["image-color"] = ui.colour(list(color))
        if image and image.startswith("q4-decl/"):
            return ui.picture(name, image, props, fit="fill")
        if not image:
            props["background-color"] = props.pop("image-color")
            return ui.group(name, props)
        doc.bind(name + ".image", name, "image", S(doc.string(image)))
        return ui.picture(name, "_white", props, fit="fill")

    def frame(name, x, y, width, height, color, brightness=None):
        # One virtual pixel on each axis, including at widescreen aspect ratios.
        sides = [picture(name + "-top", x, y, width, 1, color=color),
                 picture(name + "-bottom", x, y + height - 1, width, 1, color=color),
                 picture(name + "-left", x, y + 1, 1, height - 2, color=color),
                 picture(name + "-right", x + width - 1, y + 1, 1, height - 2, color=color)]
        if brightness:
            level = S(doc.number(brightness, 1))
            tint = [op("*", channel, level) for channel in color[:3]] + [color[3]]
            for side in sides:
                doc.bind(side["id"] + ".tint", side["id"], "background-color", tint)
        return sides

    hidden = {**ui.FULL, "display": ui.keyword("none")}
    layers = [picture("backdrop", 106, 41, 430, 425, "background")]
    materials = "q4-decl/jk3/saber_menu/"
    layers.append(picture("title", 126, 46, 390, 28, materials + "menu_blendbox"))
    for i in range(3):
        name = f"category-{i}"
        doc.show(name, op("==", S(doc.number("focusCategory", -1)), i))
        layers.append(ui.group(name, hidden, [
            picture(name + "-art", 121, 113 + 16 * i, 180, 16, materials + "menu_buttonback")
        ]))
    for name, top, height in (("single", 98, 120), ("primary", 92, 55), ("secondary", 162, 55)):
        items = frame(name, 307, top, 160, height, (0, 0, .8, 1))
        items.extend((picture(name + "-up", 450, top + 1, 16, 16, "up"),
                      picture(name + "-track", 450, top + 16, 16, height - 31, "track"),
                      picture(name + "-down", 450, top + height - 17, 16, 16, "down"),
                      picture(name + "-thumb", 450, top + 1, 16, 16, "thumb")))
        doc.bind(name + ".thumb", name + "-thumb", "top", op("*", S(doc.number(name + "_thumb")), 100 / 480))
        doc.show(name, S(doc.boolean(name)))
        layers.append(ui.group(name, hidden, items))
    for hand, x in enumerate((122, 377)):
        swatches = []
        for i, color in enumerate(("blue", "green", "orange", "purple", "yellow", "red")):
            name = f"swatch{hand * 6 + i}"
            swatches.extend(frame(name, x + 25 * i, 239, 24, 24, (.33, .33, .5, 1), name))
            chip = name + "-chip"
            intensity = S(doc.number(name + "Tint", .75))
            swatches.append(picture(chip, x + 1 + 25 * i, 240, 22, 22, materials + "saber_icon_" + color))
            doc.bind(chip + ".tint", chip, "image-color", [intensity, intensity, intensity, 1])
        if hand:
            doc.show("second-colors", S("secondary"))
            layers.append(ui.group("second-colors", hidden, swatches))
        else:
            layers.extend(swatches)
    layers.extend(frame("apply", 247, 402, 150, 32, (1, .682, 0, 1)))
    doc.show("commit", S(doc.boolean("applyFocus")))
    layers.append(ui.group("commit", hidden, [
        picture("commit-art", 266, 401, 110, 32, materials + "menu_buttonback")
    ]))
    roles = ["title", "type", "category0", "category1", "category2"]
    for hand, rows in enumerate((7, 3)):
        roles.extend([f"heading{hand}", f"color{hand}"])
        roles.extend(f"hilt{hand}_{row}" for row in range(rows))
    layers.extend(_campaign_labels(doc, roles))
    # Item_ListBox_Paint applies the selection over the feeder text. Wheel
    # input may scroll the selected hilt completely outside its own list.
    for hand in range(2):
        name = f"selection{hand}"
        position = S(doc.number(name, -1))
        visible = op(">=", position, 0)
        if hand:
            visible = op("&&", S("secondary"), visible)
        props = ui.absolute(ui.length(310 * 100 / 640, "%"), ui.length(0, "%"),
                            ui.length(140 * 100 / 640, "%"), ui.length(16 * 100 / 480, "%"))
        props.update({"display": ui.keyword("none"), "background-color": ui.colour([.5, .5, .5, .5])})
        doc.bind(name + ".top", name, "top", op("*", position, 100 / 480))
        doc.show(name, visible)
        layers.append(ui.group(name, props, []))
    footer = S(doc.boolean("footer"))
    doc.show("saber-body", NOT(footer))
    doc.show("saber-footer", footer)
    return doc.build(ui.group("saber-root", ui.FULL, [
        ui.group("saber-body", hidden, layers),
        ui.group("saber-footer", hidden, _campaign_labels(doc, ["apply", "description"])),
    ]))
