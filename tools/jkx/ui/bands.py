# Copyright (C) 2026 JKX
"""Academy title bands in the original two independently animated frames."""
import build_retained_screens as ui
from retained_join_game import _sel


def _paths(side):
    # Each 512 x 256 half reaches the centre seam. The outside margins
    # differ by one pixel. Rows 120–123 and 163–166 are fully opaque.
    left = side == "menu_boxes_left"
    x0, x1 = (4, 512) if left else (0, 507)
    paths = []
    for name, row, edge0, edge1 in (
        ("upper", 119, ui.rgb("#49489d", (152 if left else 162) / 255),
         ui.rgb("#2b2a6d", (66 if left else 87) / 255)),
        ("lower", 162, ui.rgb("#5a59c6", (209 if left else 222) / 255),
         ui.rgb("#1e1d5c", (40 if left else 63) / 255)),
    ):
        start, end = {"fraction": x0 / 512}, {"fraction": x1 / 512}
        top, bottom = {"fraction": row / 256}, {"fraction": (row + 6) / 256}
        ink = ui.rgb("#6464eb")
        fill = ui.linear((0, top), (0, bottom), [(0, edge0), (.25, ink), (.75, ink), (1, edge1)])
        paths.append(ui.path(name, [(start, top), (end, top), (end, bottom), (start, bottom)], fill=fill))
    return paths


def menu_bands(page):
    """Keep title transitions on the outer frame and source visibility on its bands."""
    nodes = {node["id"]: node for node in ui.walk_nodes(page["root"])}
    for binding in list(page.get("bindings", ())):
        if binding["property"] != "image":
            continue
        expr = binding["value"]
        if not isinstance(expr, dict):
            continue
        condition = None
        if expr.get("op") == "select":
            condition, source, empty = expr["args"]
            if empty or not isinstance(source, str) or not source.startswith("q4-decl/jk3/"):
                continue
            side = source.split("/")[-1]
        else:
            side = expr.get("state")
        if side not in ("menu_boxes_left", "menu_boxes_right"):
            continue
        node = nodes[binding["node"]]
        props = node["properties"]
        props.pop("image")
        props.pop("image-fit")
        props.pop("image-color", None)
        ident = node["id"] + "-bands"
        layer = {**ui.FULL, "pointer-events": ui.keyword("none")}
        if condition is None:
            page["state"].pop(side, None)
            page["bindings"].remove(binding)
        else:
            layer["display"] = ui.keyword("none")
            binding.update(id=ident + ".visible", node=ident, property="display",
                           value=_sel(condition, "block", "none"))
        node.update(type="group", children=[ui.vector(ident, layer, _paths(side))])
    return page
