# Copyright (C) 2026 JKX
"""Academy saber creation and combat style panels with a live 3D preview."""
from __future__ import annotations

import build_retained_screens as ui
from remastered_hud_base import HudDocument, AND, NOT, S, anchor, op


def saber_campaign_document() -> dict:
    from jkx_controls import _campaign_labels

    doc = HudDocument("jkx.saber_campaign")
    style_only = S(doc.boolean("styleOnly"))
    dual = S(doc.boolean("dual"))
    height = S(doc.number("boxHeight"))
    bottom = S(doc.number("boxBottom", 126))
    width = S(doc.number("styleWidth", 198))
    left = S(doc.number("styleLeft", 227))

    def picture(name, x, y, width, height, image=None, color=(1, 1, 1, 1)):
        # Animated lengths and fixed artwork share the native 640x480 preview's two axes.
        props = {"position": ui.keyword("absolute"), "image-color": ui.colour(list(color))}
        for prop, value, extent in (("left", x, 640), ("top", y, 480), ("width", width, 640), ("height", height, 480)):
            if isinstance(value, dict):
                props[prop] = ui.length(0, "%")
                doc.bind(name + "." + prop, name, prop, op("*", value, 100 / extent))
            else:
                props[prop] = ui.length(value * 100 / extent, "%")
        if not image:
            props["background-color"] = props.pop("image-color")
            return ui.group(name, props)
        doc.bind(name + ".image", name, "image", S(doc.string(image)))
        return ui.picture(name, "_white", props, fit="fill")

    def frame(name, x, y, width, height, color, brightness=None):
        sides = [picture(name + "-top", x, y, width, 1, color=color),
                 picture(name + "-bottom", x, y + height - 1, width, 1, color=color),
                 picture(name + "-left", x, y + 1, 1, height - 2, color=color),
                 picture(name + "-right", x + width - 1, y + 1, 1, height - 2, color=color)]
        if brightness:
            tint = [op("*", channel, brightness) for channel in color[:3]] + [color[3]]
            for side in sides:
                doc.bind(side["id"] + ".tint", side["id"], "background-color", tint)
        return sides

    def group(name, visible, children):
        doc.show(name, visible)
        return ui.group(name, {**ui.FULL, "display": ui.keyword("none")}, children)

    row = S(doc.number("focusRow", -1))
    choice = S(doc.number("focusChoice", -1))

    def highlight(name, visible, x, y, width, height):
        return group(name, visible, [picture(name + "-art", x, y, width, height, "menu_buttonback")])

    layers = [picture("background", 0, 0, 640, 480, "sabermenu_back")]
    creation = [picture("category", 4, 66, 219, 165, "sabermenu_box")]
    for column, x in (("hilts", 212), ("colors", 418)):
        creation.extend((picture(column + "-top", x, 66, 219, 60, "sabermenu_box_top"),
                         picture(column + "-middle", x, 126, 219, height, "sabermenu_box_middle"),
                         picture(column + "-bottom", x, bottom, 219, 60, "sabermenu_box_bottom")))
    creation.extend((picture("boxes-left", 0, -60, 320, 160, "menu_boxes_left"),
                     picture("boxes-right", 320, -60, 320, 160, "menu_boxes_right"),
                     picture("stance-left", left, 183, width, 40, "sabermenu_stylebox_left"),
                     picture("stance-right", 425, 183, width, 40, "sabermenu_stylebox_right")))
    creation.append(picture("creation-title", 100, 48, 440, 20, "menu_blendbox"))
    creation.append(highlight("back-focus", AND(S(doc.boolean("creating")), op("==", row, 7)), 59, 444, 130, 24))
    for i in range(3):
        creation.append(highlight(f"type-{i}", AND(op("==", row, 0), op("==", choice, i)),
                                  32, 132 + i * 20, 160, 16))
    for hand, y in enumerate((124, 170)):
        swatches = [highlight(f"hilt-{hand}", op("==", row, 1 + hand), 210, 130 + hand * 20, 210, 20)]
        for i in range(5):
            name = f"swatch{hand * 5 + i}"
            icon = "saber_icon_" + ("blue", "green", "orange", "purple", "yellow")[i]
            tint = S(doc.number(name + "Tint", .75))
            swatches.append(picture(name, 447 + 34 * i, y + 1, 22, 22, icon))
            doc.bind(name + ".tint", name, "image-color", [tint, tint, tint, 1])
            swatches.extend(frame(name, 446 + 34 * i, y, 24, 24, (.33, .33, .5, 1), S(doc.number(name, 1))))
        if hand:
            creation.append(group("second-colors", dual, swatches))
        else:
            creation.extend(swatches)
    layers.append(group("creation", NOT(style_only), creation))

    styles = []
    for name, y in (("first", 53), ("second", 118)):
        styles.extend((picture(name + "-left", 127, y, 198, 40, "sabermenu_stylebox_left"),
                       picture(name + "-right", 325, y, 198, 40, "sabermenu_stylebox_right")))
    styles.append(picture("reward-title", 100, 26, 440, 24, "menu_blendbox"))
    # saberstyle.menu moves the shared glow independently of the 140,125 hit area.
    styles.append(highlight("style-focus", op("==", row, 5), 180, 124, 380, 26))
    styles.append(picture("description-panel", 127, 160, 395, 64, color=(0, 0, .35, .7)))
    styles.extend(frame("description", 127, 160, 395, 64, (0, 0, .8, 1)))
    layers.append(group("styles", style_only, styles))
    layers.append(highlight("continue-focus", op("==", row, 6), 455, 444, 130, 24))
    roles = ["title", "type", "hilt", "blade", "choice0", "choice1", "choice2", "back", "continue", "hint"]
    for field in ("primary", "secondary", "stance", "current", "reward"):
        roles.extend((field, field + "Value"))
    roles.extend(f"styleLine{i}" for i in range(8))
    layers.extend(_campaign_labels(doc, roles))
    canvas = anchor(doc, "cc", layers, scale=1, ident="saber-canvas")
    return doc.build(ui.group("saber-root", {**ui.FULL, "background-color": ui.colour([0, 0, 0, 1])}, [canvas]))
