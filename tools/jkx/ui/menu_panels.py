# Copyright (C) 2026 JKX
"""Classic warning, settings and server panels, measured in 256-square art space."""
import build_retained_screens as ui
from bands import menu_bands
from retained_join_game import _sel
from scrollbar import _variants


def _paths(name, alpha, additive):
    # The warning frame has a brighter top and left bevel. Both blue
    # panels fade symmetrically, over different distances at the edge.
    if name == "menu_boxred":
        leading = [(0, "fc1c1e"), (1.5, "d01112"), (2.5, "840202"), (3.5, "5a0000")]
        trailing = [(0, "ac0000"), (1.5, "d02424"), (2.5, "a61717"), (4.5, "5a0000")]
    elif name == "menu_box1":
        leading = trailing = [(0, "000105"), (8, "010a27"), (14, "011041"), (22, "00134d")]
    else:
        leading = trailing = [(0, "000018"), (2.5, "020f39"), (4.5, "001e53"), (7, "01215a")]

    # GL_ONE, GL_ONE_MINUS_SRC_COLOR on the host window is a screen
    # blend. Scale the destination by (1 - source), then add the source.
    blends = ("multiply", "additive") if name == "menu_box_mp" else ("additive" if additive else "normal",)
    end, mid = {"fraction": 1}, {"fraction": .5}
    center = (mid, mid)
    for blend in blends:
        for edge, a, b, direction, stops in (
            ("top", (0, 0), (end, 0), (0, end), leading),
            ("right", (end, 0), (end, end), (0, 0), trailing),
            ("bottom", (end, end), (0, end), (end, 0), trailing),
            ("left", (0, end), (0, 0), (end, end), leading),
        ):
            colors = []
            for offset, color in stops:
                rgba = ui.rgb(color, alpha)
                if blend == "multiply":
                    rgba = [1 - c for c in rgba[:3]] + [alpha]
                colors.append((offset / 256, rgba))
            colors.append((1, colors[-1][1]))
            path = ui.path(edge + "-" + blend, [a, b, center],
                           fill=ui.linear(a, direction, colors), blend=blend)
            # Adjacent edges share a diagonal. Cover each pixel exactly once.
            path["antialias"] = False
            yield path


def menu_panels(page):
    menu_bands(page)
    nodes = {node["id"]: node for node in ui.walk_nodes(page["root"])}
    for binding in list(page.get("bindings", ())):
        if binding["property"] != "image":
            continue
        choices = list(_variants(binding["value"]))
        if len(choices) != 1:
            continue
        source, condition = choices[0]
        if isinstance(source, dict) and page["id"] == "jkx.classic_controls":
            name = source.get("state")
        elif isinstance(source, str) and source.startswith(("q4-decl/jk2/controls/", "q4-decl/jk3/controls/")):
            name = source.split("/")[-1]
        else:
            continue
        if name not in ("menu_box1", "menu_boxred", "menu_box_mp"):
            continue
        node = nodes[binding["node"]]
        props = node["properties"]
        props.pop("image")
        props.pop("image-fit")
        tint = props.pop("image-color", {}).get("value", [1] * 4)
        if tint[:3] != [1, 1, 1]:
            raise ValueError(f"Unexpected panel tint on {node['id']}")
        additive = props.pop("image-blend", {}).get("value") == "additive"
        ident = node["id"] + "-fill"
        layer = {**ui.FULL, "pointer-events": ui.keyword("none")}
        if condition is None:
            page["bindings"].remove(binding)
            page["state"].pop(name, None)
        else:
            layer["display"] = ui.keyword("none")
            binding.update(id=ident + ".visible", node=ident, property="display",
                           value=_sel(condition, "block", "none"))
        node.update(type="group", children=[ui.vector(ident, layer, list(_paths(name, tint[3], additive)))])
    return page
