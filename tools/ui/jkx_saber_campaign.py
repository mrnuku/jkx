"""Academy saber creation and combat style panels beneath the native preview and text."""
from __future__ import annotations

import build_retained_screens as ui
from remastered_hud_base import HudDocument, NOT, S, op


def saber_campaign_document() -> dict:
    doc = HudDocument("jkx.saber_campaign")
    style_only = S(doc.boolean("styleOnly"))
    dual = S(doc.boolean("dual"))
    expansion = S(doc.number("expansion"))

    def picture(name, x, y, width, height, image=None, color=(1, 1, 1, 1)):
        # Animated lengths and fixed artwork share the native 640x480 preview's two axes.
        props = {"position": ui.keyword("absolute"), "image-color": ui.colour(list(color))}
        for prop, value, extent in (("left", x, 640), ("top", y, 480), ("width", width, 640), ("height", height, 480)):
            if isinstance(value, dict):
                props[prop] = ui.length(0, "%")
                doc.bind(name + "." + prop, name, prop, op("*", value, 100 / extent))
            else:
                props[prop] = ui.length(value * 100 / extent, "%")
        if image:
            doc.bind(name + ".image", name, "image", S(doc.string(image, "_white")))
        return ui.picture(name, "_white", props, fit="fill")

    def frame(name, x, y, width, height, color, brightness=None):
        sides = [picture(name + "-top", x, y, width, 1, color=color),
                 picture(name + "-bottom", x, y + height - 1, width, 1, color=color),
                 picture(name + "-left", x, y + 1, 1, height - 2, color=color),
                 picture(name + "-right", x + width - 1, y + 1, 1, height - 2, color=color)]
        if brightness:
            tint = [op("*", channel, brightness) for channel in color[:3]] + [color[3]]
            for side in sides:
                doc.bind(side["id"] + ".tint", side["id"], "image-color", tint)
        return sides

    def group(name, visible, children):
        doc.show(name, visible)
        return ui.group(name, {**ui.FULL, "display": ui.keyword("none")}, children)

    layers = [picture("background", 0, 0, 640, 480, "sabermenu_back")]
    creation = [picture("category", 4, 66, 219, 165, "sabermenu_box")]
    height = op("*", 44, expansion)
    for column, x in (("hilts", 212), ("colors", 418)):
        creation.extend((picture(column + "-top", x, 66, 219, 60, "sabermenu_box_top"),
                         picture(column + "-middle", x, 126, 219, height, "sabermenu_box_middle"),
                         picture(column + "-bottom", x, op("+", 126, height), 219, 60, "sabermenu_box_bottom")))
    width = op("*", 198, op("-", 1, expansion))
    creation.extend((picture("boxes-left", 0, -60, 320, 160, "menu_boxes_left"),
                     picture("boxes-right", 320, -60, 320, 160, "menu_boxes_right"),
                     picture("stance-left", op("-", 425, width), 183, width, 40, "sabermenu_stylebox_left"),
                     picture("stance-right", 425, 183, width, 40, "sabermenu_stylebox_right")))
    for hand, y in enumerate((124, 170)):
        swatches = []
        for i in range(5):
            name = f"swatch{hand * 5 + i}"
            swatches.extend(frame(name, 446 + 34 * i, y, 24, 24, (.33, .33, .5, 1), S(doc.number(name, 1))))
        if hand:
            creation.append(group("second-colors", dual, swatches))
        else:
            creation.extend(swatches)
    layers.append(group("creation", NOT(style_only), creation))

    styles = []
    for row, y in (("first", 53), ("second", 118)):
        styles.extend((picture(row + "-left", 127, y, 198, 40, "sabermenu_stylebox_left"),
                       picture(row + "-right", 325, y, 198, 40, "sabermenu_stylebox_right")))
    styles.append(picture("description-panel", 127, 160, 395, 64, color=(0, 0, .35, .7)))
    styles.extend(frame("description", 127, 160, 395, 64, (0, 0, .8, 1)))
    layers.append(group("styles", style_only, styles))
    return doc.build(ui.group("saber-root", ui.FULL, layers))
