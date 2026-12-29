# Copyright (C) 2026 JKX
"""Academy MP vehicledamagehud and enemyvehicledamagehud layered rig art."""

import build_retained_screens as ui
from remastered_hud_base import HudDocument, S, op, sel


def _panel(doc, key, left):
    layers = []

    def value(field):
        return S(doc.number(key + "." + field))

    def layer(field, tint):
        name = key + "-" + field
        icon = S(doc.string(key + ".veh_" + field))
        props = {**ui.FULL, "display": ui.keyword("none"), "image-color": ui.colour([1, 1, 1, 1])}
        doc.show(name, op("!=", icon, ""))
        doc.bind(name + ".graphic", name, "image", icon)
        doc.bind(name + ".tint", name, "image-color", tint)
        layers.append(ui.picture(name, "", props, fit="fill"))

    recovery = value("recovery")
    layer("dmgIndicBackground", [1, recovery, recovery, 1])
    layer("dmgIndicFrame", [1, 1, 1, 1])
    layer("dmgIndicShield", [0, .613, .097, value("shields")])
    # CG_DrawVehicleDamage fades only the hull icons. Both damage bits
    # together mean the part is gone, not another level of red.
    alpha = value("alpha")
    for part in ("front", "back", "left", "right"):
        damage = value(part + "Damage")
        gone = op("==", damage, 3)
        layer("icon_" + part, [sel(gone, .25, sel(op(">", damage, 0), 1, 0)),
                              sel(gone, .25, sel(op("<", damage, 2), 1, 0)), sel(gone, .25, 0), alpha])

    # The 100x100 panels use the full 640x480 viewport, including the
    # (5,10) offset from the menu origin in ui/hud.menu.
    bounds = ui.absolute(ui.length(100 * left / 640, "%"), ui.length(100 * 378 / 480, "%"),
                         ui.length(100 * 100 / 640, "%"), ui.length(100 * 100 / 480, "%"))
    if key == "target":
        bounds["display"] = ui.keyword("none")
        doc.show(key, S(doc.boolean("targetVisible")))
    return ui.group(key, bounds, layers)


def document():
    doc = HudDocument("jkx.status_damage")
    panels = [_panel(doc, "pilot", 5), _panel(doc, "target", 535)]
    return doc.build(ui.group("damage-root", ui.FULL, panels))
