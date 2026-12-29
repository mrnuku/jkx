# Copyright (C) 2026 JKX
"""Jedi CG_DrawNumField, NUM_FONT_SMALL. Editable outlines on a 6 by 12 grid."""
import build_retained_screens as ui
from panels import rect
from remastered_hud_base import op, sel, svg_path, u


_GLYPHS = (
    "M1 0H5L6 1V10L5 11H1L0 10V1Z M2 2H4V9H2Z",
    "M0 0H3L4 1V9H5V11H0V9H2V2H0Z",
    "M0 0H5L6 1V6L5 7H2V9H6V11H0V5H4V2H0Z",
    "M0 0H5L6 1V5L5 5.5L6 6V10L5 11H0V9H4V6.5H2V4.5H4V2H0Z",
    "M0 0H2V4.5H4V0H6V11H4V6.5H0Z",
    "M0 0H6V2H2V4.5H5L6 5.5V10L5 11H0V9H4V6.5H0Z",
    "M1 0H6V2H2V4.5H5L6 5.5V10L5 11H1L0 10V1Z M2 6.5H4V9H2Z",
    "M0 0H5L6 1V11H4V2H0Z",
    "M1 0H5L6 1V5L5 5.5L6 6V10L5 11H1L0 10V6L1 5.5L0 5V1Z M2 2H4V4.5H2Z M2 6.5H4V9H2Z",
    "M1 0H5L6 1V11H4V6.5H1L0 5.5V1Z M2 2H4V4.5H2Z",
)


def digits(doc, ident, box, value, tint, *, count=3, pad=False):
    """Select one outline per column even when the dial has a scale transform."""
    x, y, w, h = box
    if not 1 <= count <= 5 or w <= 0 or h <= 0:
        raise ValueError(f"Invalid field dimensions for {ident}")
    glyphs = [svg_path(f"d{i}", path, matrix=(u(w) / 6, 0, 0, u(h) / 12, 0, 0),
                       fill=ui.solid([1, 1, 1, 1]), rule="evenodd") for i, path in enumerate(_GLYPHS)]
    value = op("clamp", value, 0, 10 ** count - 1)
    columns = []
    for i in range(count):
        key = f"{ident}-{i}"
        place = 10 ** (count - i - 1)
        digit = op("%", op("floor", op("/", value, place)), 10)
        ink = []
        for n, outline in enumerate(glyphs):
            name = f"{key}-d{n}"
            props = {**rect(0, 0, w, h), "display": ui.keyword("none"),
                     "background-color": ui.colour([1, 1, 1, 1])}
            ink.append(ui.group(name, props, mask={"paths": [outline]}))
            doc.bind(name + ".show", name, "display", sel(op("==", digit, n), "block", "none"))
            doc.bind(name + ".ink", name, "background-color", list(tint))
        # Leading zeros advance w+2, significant digits w+1. Without
        # padding, skip w units per absent digit after a two-unit inset.
        left = u(i * w + (0 if pad else 2))
        for j in range(i):
            left = op("+", left, sel(op("<", value, 10 ** (count - j - 1)), u(2 if pad else 0), u(1)))
        column = ui.group(key, rect(0, 0, w, h), ink)
        doc.bind(key + ".left", key, "left", left)
        if not pad and place > 1:
            column["properties"]["display"] = ui.keyword("none")
            doc.bind(key + ".show", key, "display", sel(op(">=", value, place), "block", "none"))
        columns.append(column)
    return ui.group(ident, rect(x, y, count * (w + 2), h), columns)
