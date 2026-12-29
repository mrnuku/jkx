# Copyright (C) 2026 JKX
"""Retained Jedi panels in the local 640 by 480 menu coordinate system."""
import build_retained_screens as ui
from remastered_hud_base import u


def rect(x, y, width, height):
    return ui.absolute(u(x), u(y), u(width), u(height))


def artwork(ident, material, box, uv=(0, 0, 1, 1)):
    """Keep complex art as a material. UV endpoints are in atlas coordinates."""
    props = {**rect(*box), "pointer-events": ui.keyword("none")}
    if uv != (0, 0, 1, 1):
        for axis, start, end in zip("xy", uv[:2], uv[2:], strict=True):
            if end <= start:
                raise ValueError(f"{ident} needs a positive {axis} span")
            # VectorElement::RenderImage scales the window around its centre.
            props["image-offset-" + axis] = ui.number((start + end - 1) / 2)
            props["image-scale-" + axis] = ui.number(end - start)
    return ui.picture(ident, material, props, fit="fill")


def panel(ident, box, fill, *, border=None, size=1, sides="full", children=(), clip=False):
    """Window_Paint solid or gradient fill, optional border and local content.

    Pass an RUI paint for fill and RGBA for border. Geometry stays behind
    child controls and must never intercept their focus or pointer events.
    """
    _, _, width, height = box
    inset = size if border is not None else 0
    if min(width, height) <= 0 or (border is not None and
            (size <= 0 or 2 * size >= min(width, height) or sides not in ("full", "horizontal", "vertical"))):
        raise ValueError(f"Invalid panel or frame dimensions for {ident}")
    paths = []

    def quad(key, left, top, right, bottom, paint):
        paths.append(ui.path(key, [(u(x), u(y)) for x, y in (
            (left, top), (right, top), (right, bottom), (left, bottom))], fill=paint))

    if fill:
        # Both ui_shared implementations subtract borderSize + 1 from
        # extent, leaving just one unit on the far edge even for thick frames.
        far = 1 if border is not None else 0
        quad("fill", inset, inset, width - far, height - far, fill)
    if border is not None:
        paint = ui.solid(list(border))
        if sides != "vertical":
            quad("top", 0, 0, width, size, paint)
            quad("bottom", 0, height - size, width, height, paint)
        if sides != "horizontal":
            quad("left", 0, 0, size, height, paint)
            quad("right", width - size, 0, width, height, paint)
    props = rect(*box)
    if clip:
        props["overflow"] = ui.keyword("hidden")
    layers = []
    if paths:
        layers.append(ui.vector(ident + "-paint", {**ui.FULL, "pointer-events": ui.keyword("none")}, paths))
    return ui.group(ident, props, [*layers, *children])
