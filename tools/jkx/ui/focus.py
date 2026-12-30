# Copyright (C) 2026 JKX
"""Two-axis light falloff for the flat controls bank, in Classic menu coordinates."""
import build_retained_screens as ui
from retained_join_game import _sel


# Both titles share the caption strip. Their 128x32 focus halos have a
# broader horizontal shoulder and nearly black top and bottom margins.
PROFILES = {
    "menu_buttonback": (("#000002", "#000719", "#002863", "#012c70", "#012e72",
                         "#012c70", "#012a6a", "#00081b", "#000002"),
                        ((0, 0), (.04, .03), (.14, .56), (.25, .89), (.5, 1),
                         (.75, .91), (.86, .58), (.96, .03), (1, 0))),
    "menu_blendbox": (("#000d23", "#011f43", "#022d5a", "#00376c", "#013d73",
                       "#00386b", "#013162", "#002043", "#001126"),
                      ((0, 0), (.055, 0), (.09, .27), (.15, .76), (.21, .99),
                       (.79, .99), (.85, .79), (.91, .27), (.945, 0), (1, 0))),
}


def _source(expr, target):
    """Project the original selection onto either geometry or surviving material."""
    if isinstance(expr, dict) and expr.get("op") == "select":
        condition, yes, no = expr["args"]
        a, b = _source(yes, target), _source(no, target)
        return a if a == b else _sel(condition, a, b)
    # hud/player and saber_menu have four scrolling static stages.
    # Their names match these flat controls but their rendering does not.
    for name in PROFILES:
        if expr in ("q4-decl/jk2/controls/" + name, "q4-decl/jk3/controls/" + name):
            return "" if target is None else (("academy-" if "/jk3/" in expr else "") + name) == target
    return expr if target is None else False


def _patch(name, ident):
    from ticks import _strip

    if name.startswith("academy-"):
        from classic_menu import highlight
        return ui.group(ident, {**ui.FULL, "pointer-events": ui.keyword("none")},
                        [highlight(ident + "-light", ui.FULL)])

    # controls.mtr uses straight alpha on an opaque JPEG. Retain the black
    # shoulders under the masked light, including during focus fades.
    light = _strip(ident + "-light", dict(ui.FULL), *PROFILES[name])
    return ui.group(ident, {**ui.FULL, "background-color": ui.colour([0, 0, 0, 1]),
                            "pointer-events": ui.keyword("none")}, [light])


def menu_focus(page):
    bindings = page.get("bindings", [])
    nodes = {n["id"]: n for n in ui.walk_nodes(page["root"])}
    retained = []
    dynamic = {b["node"] for b in bindings if b["property"] == "image"}
    for ident, node in nodes.items():
        if node["type"] == "image" and ident not in dynamic:
            value = node["properties"]["image"]["value"]
            if _source(value, None) != value:
                bindings.append({"node": ident, "property": "image", "value": value})
    for binding in bindings:
        if binding["property"] != "image":
            retained.append(binding)
            continue
        source = binding["value"]
        remaining = _source(source, None)
        if remaining == source:
            retained.append(binding)
            continue
        node = nodes[binding["node"]]
        props = node["properties"]
        if node["type"] != "image" or "image-blend" in props or "image-color" in props:
            raise ValueError(f"Unexpected focus image style on {node['id']}")
        props.pop("image")
        props.pop("image-fit")
        node.update(type="group", children=[])
        if remaining:
            ident = node["id"] + "-texture"
            node["children"].append(ui.picture(ident, "", dict(ui.FULL), fit="fill"))
            retained.append({**binding, "node": ident, "value": remaining})
        for name in (*PROFILES, *("academy-" + key for key in PROFILES)):
            visible = _source(source, name)
            if visible is False:
                continue
            ident = node["id"] + "-" + name
            patch = _patch(name, ident)
            if visible is not True:
                patch["properties"]["display"] = ui.keyword("none")
                retained.append({"id": ident + ".visible", "node": ident, "property": "display",
                                 "value": _sel(visible, "block", "none")})
            node["children"].append(patch)
    bindings[:] = retained
