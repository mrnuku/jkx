# Copyright (C) 2026 JKX
"""CG_DrawWeaponSelect, CG_DrawForceSelect and CG_DrawInventorySelect."""

import build_retained_screens as ui
from digits import digits
from panels import rect
from remastered_hud_base import AND, NOT, S, HudDocument, anchor, op, sel, text_box, u


def icon_rect(offset, force=False, inventory=False):
    # The center consumes two side widths. CG_DrawInvenSelect leaves
    # sixteen units between icons instead of the usual twelve.
    side = 30 if force else 40
    size = side if offset else 2 * side
    x = 320 + offset * (side + (16 if inventory else 12)) - (side if offset <= 0 else 0)
    return x, 440 - size // 2, size, size


def document():
    doc = HudDocument("jkx.status_selector")
    scale = S(doc.number("hud.scale", 1))
    width = S(doc.number("hud.width", 960))
    doc.number("hud.bottom")
    arena, academy, force, inventory, empty = (S(doc.boolean("jk." + key))
                                              for key in ("arena", "academy", "force", "inventory", "empty"))
    blue = [.567, .685, 1, .75]
    layers = []
    for i in range(7):
        offset = i - 3
        key = f"icon{i}"
        asset = S(doc.string("jk." + key))
        amount = S(doc.number(f"jk.count{i}", -1))
        normal = icon_rect(offset)
        power = icon_rect(offset, force=True)
        item = icon_rect(offset, inventory=True)
        props = {**rect(*normal), "display": ui.keyword("none"), "opacity": ui.number(1)}
        for j, prop in enumerate(("left", "top", "width", "height")):
            value = sel(force, u(power[j]), sel(inventory, u(item[j]), u(normal[j])))
            doc.bind(key + "." + prop, key, prop, value)
        if offset:
            fade = AND(NOT(force), NOT(arena), NOT(inventory))
            doc.bind(key + ".opacity", key, "opacity", sel(fade, .6, 1))
        doc.bind(key + ".image", key, "image", asset)
        doc.show(key, op("!=", asset, ""))
        layers.append(ui.picture(key, "_white", props, fit="fill"))
        # SP keeps an exhausted stack in the center and shows a real zero.
        counter = key + "-quantity"
        x = item[0] + (30 if offset else 60)
        layers.append(digits(doc, counter, (x, 450 if offset else 410, 6, 12), amount, blue, count=2))
        layers[-1]["properties"]["display"] = ui.keyword("none")
        doc.show(counter, AND(inventory, op(">=", amount, 0)))

    label = S(doc.string("jk.label"))
    small = AND(academy, NOT(arena), NOT(inventory))
    inventory_color = [.312, .75, .621, 1]
    weapon_color = [.875, .718, .121, 1]
    ink = [sel(empty, b, sel(force, b, sel(inventory, a, w))) for a, b, w in zip(inventory_color, blue, weapon_color)]
    for compact in (False, True):
        for shadow in (True, False):
            key = ("small" if compact else "normal") + ("-shadow" if shadow else "-label")
            shift = 2 if shadow else 0
            size = 27 if compact else 30
            node = text_box(key, "#str_230007", face="lowpixel", size=size,
                            colour=[0, 0, 0, .8] if shadow else [1, 1, 1, 1],
                            baseline=u(476 + shift), center=u(320 + shift), width=u(412),
                            extra={"overflow": ui.keyword("hidden"), "text-overflow": ui.keyword("ellipsis")})
            node["properties"]["display"] = ui.keyword("none")
            top = node["properties"]["top"]["value"]
            doc.bind(key + ".text", key, "text", label)
            doc.bind(key + ".top", key, "top", op("-", top, sel(empty, u(24), sel(arena, u(1), 0))))
            doc.show(key, AND(op("!=", label, ""), small if compact else NOT(small)))
            if not shadow:
                doc.bind(key + ".ink", key, "color", ink)
            layers.append(node)
    # The dials stay pinned to the corners as HUD scale changes. Keep
    # the complete seven-slot inventory (including the right counter)
    # inside the gap instead of hiding the outer icons behind the dials.
    margin = op("*", sel(academy, u(112), u(90)), scale)
    gap = op("-", width, op("*", 2, margin))
    fit = op("min", scale, op("/", op("max", u(192), gap), u(428)))
    return doc.build(ui.group("selectors", {**ui.FULL, "pointer-events": ui.keyword("none")},
                              [anchor(doc, "bc", layers, scale=fit)]))
