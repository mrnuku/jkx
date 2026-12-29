# Copyright (C) 2026 JKX
"""Outcast team chat, Academy chat box, votes and shared arena message rows."""

import build_retained_screens as ui
from remastered_hud_base import HudDocument, S, op, sel, u
from status_scores import name_runs


def message_rows(ident, *, centered=False):
    doc = HudDocument(ident)
    count = S(doc.number("rowCount"))
    layers = []
    # arenaMessageRowsMP_t submits wrapped messages in groups of four.
    # Preserve the physical line breaks and inherited caret colors.
    for i in range(4):
        key = f"row{i}"
        size = op("*", u(1), S(doc.number(key + "size", 15)))
        line = name_runs(doc, key, 0, 0, 640, size, centered=centered)
        if not centered:
            right = S(doc.boolean(key + "right"))
            for label in line["children"]:
                name = label["id"]
                doc.bind(name + ".align", name, "text-align", sel(right, "right", "left"))
        box = ui.absolute(ui.length(0, "%"), 0, ui.length(100, "%"), u(40))
        box["display"] = ui.keyword("none")
        for field in ("left", "width"):
            doc.bind(key + "." + field, key, field, op("*", S(doc.number(key + field)), 100 / 640))
        doc.bind(key + ".top", key, "top", op("*", S(doc.number(key + "top")), u(1)))
        doc.show(key, op(">", count, i))
        layers.append(ui.group(key, box, [line]))
    return doc.build(ui.group("messages", ui.FULL, layers))


def document():
    return message_rows("jkx.status_chat")
