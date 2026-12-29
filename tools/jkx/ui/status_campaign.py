# Copyright (C) 2026 JKX
"""Outcast and Academy SP layers in CG_Draw2D submission order."""

import build_retained_screens as ui
from panels import rect
from remastered_hud_base import AND, HudDocument, S, anchor, op, sel, text_box, transform_value, u


def _meter(doc, boss):
    # CG_DrawStats inverts both texture axes for the top-centre frame.
    name = "boss" if boss else "mount"
    x, y = (256, 0) if boss else (2, 416)
    background = rect(x + (22 if boss else 12), y + (18 if boss else 14), 94, 32)
    background["background-color"] = ui.colour([0, 0, 0, .3])
    bar = rect(x + (25 if boss else 16), y + (22 if boss else 23), 0, 19)
    bar["background-color"] = ui.colour([1, 0, 0, .5])
    doc.bind(name + ".health", name + "-health", "width", op("*", u(87), S(doc.number("health"))))
    if not boss:
        # A driven walker combines pilot and hull health. A gun uses red.
        blue = S(doc.boolean("walker"))
        doc.bind("mount.tint", "mount-health", "background-color",
                 [sel(blue, 0, 1), sel(blue, .25, 0), sel(blue, 1, 0), .5])
    frame = rect(x, y, 128, 64)
    if boss:
        frame["transform"] = transform_value(deg=180)
    doc.bind(name + ".frame", name + "-frame", "image", S(doc.string("healthFrame")))
    return [ui.group(name + "-back", background), ui.group(name + "-health", bar),
            ui.picture(name + "-frame", "", frame, fit="fill")]


def document():
    doc = HudDocument("jkx.status_campaign")
    for key in ("width", "height", "left", "right", "top", "bottom", "scale"):
        doc.number("hud." + key, 1 if key == "scale" else 0)
    layers = []
    phase = S(doc.string("phase"))

    def layer(key, edge, *children, scale="hud.scale"):
        panel = anchor(doc, edge, list(children), scale=scale, ident=key)
        panel["properties"]["display"] = ui.keyword("none")
        doc.show(key, op("==", phase, key))
        layers.append(panel)

    def line(key, top, colour, *, string=None, size=27, **position):
        label = text_box(key, string, face="lowpixel", size=size, colour=colour,
                         baseline=u(top + 16), width=u(630), **(position or {"center": u(320)}))
        if not string:
            doc.bind(key + ".text", key, "text", S(doc.string(key)))
        return label

    battery = ui.picture("charge", "", rect(605, 295, 24, 32), fit="fill")
    doc.bind("charge.image", "charge", "image", S(doc.string("battery")))
    battery["properties"]["opacity"] = ui.number(1)
    doc.bind("charge.alpha", "charge", "opacity", S(doc.number("chargeAlpha")))
    layer("indicators", "br", battery)
    layer("recovery", "bl", ui.picture("rage", "q4-decl/jk3/classic/f_icon_ragerec",
                                       rect(96, 400, 40, 40), fit="fill"))
    layer("boss", "tc", *_meter(doc, True))
    layer("mount", "bl", *_meter(doc, False))
    gold = [.996, .796, .398, 1]
    layer("warning", "tc", line("insufficient", 64, gold, string="#str_981194", size=24))

    icon = ui.picture("item", "", rect(573, 340, 48, 48), fit="fill")
    doc.bind("item.image", "item", "image", S(doc.string("pickupImage")))
    icon["properties"]["opacity"] = ui.number(1)
    doc.bind("item.alpha", "item", "opacity", S(doc.number("pickupAlpha")))
    doc.bind("item.y", "item", "top", sel(S(doc.boolean("academy")), u(320), u(340)))
    layer("pickup", "br", icon)
    layer("hint", "tl", ui.picture("use", "q4-decl/jk3/classic/useablehint", rect(50, 285, 64, 64), fit="fill"))
    # Raven computes the left edge with the small face but draws at medium size.
    for name in ("datapad", "power", "objective"):
        label = line(name, 0, [.953, .378, .250, 1], x=0)
        label["properties"]["display"] = ui.keyword("none")
        doc.show(name, AND(op("==", phase, "notice"), op("!=", S(name), "")))
        doc.bind(name + ".x", name, "left", op("*", S(doc.number(name + "Left")), S("hud.width")))
        doc.bind(name + ".y", name, "top", op("*", u(1), S(doc.number(name + "Top"))))
        for prop in ("font-size", "line-height"):
            doc.bind(name + "." + prop, name, prop, op("*", 27, S("hud.scale")))
        layers.append(label)
    layer("weapon", "tc", line("weaponName", 3, [1, 1, 1, 1], size=24))
    layer("clock", "tr", line("clockText", 2, gold, right=u(635)))
    return doc.build(ui.group("campaign-root", ui.FULL, layers))
