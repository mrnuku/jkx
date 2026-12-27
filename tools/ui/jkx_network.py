"""Outcast and Academy network indicators on the 640 by 480 arena canvas."""

import build_retained_screens as ui
from remastered_hud_base import HudDocument, S


def network_document() -> dict:
    doc = HudDocument("jkx.arena_network")
    layers = []
    for key, top in (("lag", 336), ("net", 432)):
        props = ui.absolute(ui.length(92.5, "%"), ui.length(top * 100 / 480, "%"),
                            ui.length(7.5, "%"), ui.length(10, "%"))
        props["display"] = ui.keyword("none")
        doc.show(key, S(doc.boolean(key)))
        doc.bind(key + ".image", key, "image", S(doc.string(key + "Image", "_white")))
        layers.append(ui.picture(key, "_white", props, fit="fill"))
    return doc.build(ui.group("network-root", ui.FULL, layers))
