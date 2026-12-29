# Copyright (C) 2026 JKX
from build_retained_screens import (FULL, absolute, group, keyword, linear, number,
                                    path, picture, rgb, solid, vector, walk_nodes)
from retained_join_game import _and, _not, _sel


ARROWS = ("scrollbar_arrow_up_a", "scrollbar_arrow_dwn_a", "scrollbar_arrow_left", "scrollbar_arrow_right")


def _arrow(leaf, academy):
    # Outcast uses a hollow rim. Academy fills the centre and flattens
    # the tip. Use box fractions so the control owns the target size.
    def turn(x, y):
        x, y = ((x, y), (x, 32-y), (y, x), (32-y, x))[ARROWS.index(leaf)]
        return {"fraction": x / 32}, {"fraction": y / 32}

    outer = [(14, 2), (18, 2), (32, 30), (31, 32), (1, 32), (0, 30)]
    shape = path("arrow", [turn(*xy) for xy in outer])
    if not academy:
        hole = path("cutout", [turn(16, 11), turn(25, 28), turn(7, 28)])
        shape["commands"].extend({**c, "id": "inner-" + c["id"]} for c in hole["commands"])
        shape["fillRule"] = "evenodd"
    return shape


def menu_paths(title, bank, leaf):
    """Retail list controls and separators. Keep the two luminous thumb images."""
    academy = title == "jk3"
    end = {"fraction": 1}
    if leaf == "scrollbar":
        edge, center = ("#6363e5", "#000134") if academy else ("#09274b", "#011132")
        rail = linear((0, 0), (end, 0), [(0, rgb(edge)), (.1, rgb(center)), (.9, rgb(center)), (1, rgb(edge))])
        return [path("rail", [(0, 0), (end, 0), (end, end), (0, end)], fill=rail,
                     blend="additive" if bank == "controls" else None)]
    if leaf == "menu_line":
        # The lower four rows of Outcast's eight-row separator are clear.
        half = {"fraction": .5}
        shape = path("separator", [(0, 0), (end, 0), (end, half), (0, half)])
    else:
        shape = _arrow(leaf, academy)
    if academy:
        return [{**shape, "fill": solid(rgb("#5050c9" if leaf in ARROWS[:2] else "#5f5fff"))}]
    if bank == "controls":
        # GL_ONE, GL_ONE_MINUS_SRC_ALPHA attenuates the background, then
        # adds the full blue component. Straight alpha alone darkens it.
        return [{**shape, "id": "shade", "fill": solid([0, 0, 0, 110/255])},
                {**shape, "fill": solid(rgb("#0072ca")), "blend": "additive"}]
    return [{**shape, "fill": solid(rgb("#0072ca", 110/255))}]


def _variants(source, visible=None):
    if isinstance(source, dict) and source.get("op") == "select":
        condition, yes, no = source["args"]
        for value, when in ((yes, condition), (no, _not(condition))):
            yield from _variants(value, _and(visible, when) if visible is not None else when)
    elif source:
        yield source, visible


def _hud_source(page, source):
    """Only convert known list roles. Portraits and luminous thumbs stay images."""
    if not isinstance(source, dict) or "state" not in source:
        return source
    leaf = source["state"]
    if page == "jkx.saber_setup":
        leaf = {"up": ARROWS[0], "track": "scrollbar", "down": ARROWS[1]}.get(leaf)
    if leaf not in (*ARROWS, "scrollbar", "menu_line"):
        return source
    if page in ("jkx.classic_controls", "jkx.force_allocation"):
        if leaf == "menu_line":
            return "q4-decl/jk2/controls/menu_line"
        return _sel({"state": "academy"}, "q4-decl/jk3/controls/" + leaf, "q4-decl/jk2/controls/" + leaf)
    if page in ("jkx.classic_siege", "jkx.saber_setup"):
        bank = "player_setup" if leaf in ARROWS[2:] else "saber_menu"
        return f"q4-decl/jk3/{bank}/{leaf}"
    return source


def menu_geometry(page):
    """Keep authored hit boxes, transitions and per-title visibility on the original node."""
    bindings = page.get("bindings", [])
    images = {b["node"]: b for b in bindings if b["property"] == "image"}
    for node in walk_nodes(page["root"]):
        if node["type"] != "image":
            continue
        binding = images.get(node["id"])
        props = node["properties"]
        source = (binding or props["image"])["value"]
        variants = list(_variants(_hud_source(page["id"], source)))
        if not variants or not all(isinstance(s, str) and s.startswith(("q4-decl/jk2/", "q4-decl/jk3/"))
                                   and s.split("/")[-1] in (*ARROWS, "scrollbar", "menu_line")
                                   for s, _ in variants):
            continue
        props.pop("image")
        props.pop("image-fit")
        props.pop("image-color", None)
        props.pop("image-blend", None)
        if binding:
            bindings.remove(binding)
            if isinstance(source, dict) and "state" in source:
                page["state"].pop(source["state"], None)
        node.update(type="group", children=[])
        for source, visible in variants:
            _, title, bank, leaf = source.split("/")
            ident = node["id"] + "-" + title
            layer = {**FULL, "pointer-events": keyword("none")}
            if visible is not None:
                layer["display"] = keyword("none")
                bindings.append({"id": ident + ".visible", "node": ident, "property": "display",
                                 "value": _sel(visible, "block", "none")})
            node["children"].append(vector(ident, layer, menu_paths(title, bank, leaf)))
    return page


def classic_scrollbar(doc, name, viewport, label_key, active, academy, bounds, step=24):
    """Item_ListBox_Paint in retained coordinates. Keep capture, repeat and focus on one native control."""
    def image(part, leaf, props):
        ident = name + "-" + part
        # The converted declaration already owns its blend and texture stages.
        node = picture(ident, "", {**props, "pointer-events": keyword("none")}, fit="fill")
        source = _sel(academy, "q4-decl/jk3/controls/" + leaf, "q4-decl/jk2/controls/" + leaf)
        doc.bind(ident + ".image", ident, "image", _sel(active, source, ""))
        return node

    thumb = group(name + "-thumb", {**absolute(0, 0, 24, 24), "opacity": number(1)},
                  [image("grip", "scrollbar_thumb", dict(FULL))])
    track_node = group(name + "-track", absolute(left=0, top=24, bottom=24, width=24),
                       [image("rail", "scrollbar", dict(FULL)), thumb])
    states = doc.states(name, {state: [(thumb["id"], "opacity", number(.5 if state == "disabled" else 1))]
                                for state in ("default", "hover", "focus", "pressed", "disabled")})
    return group(name, bounds, [
        image("up", "scrollbar_arrow_up_a", absolute(0, 0, 24, 24)), track_node,
        image("down", "scrollbar_arrow_dwn_a", absolute(left=0, bottom=0, width=24, height=24))],
        control={"role": "scrollbar", "label": label_key, "viewport": viewport, "lineStep": step,
                 "lineButtons": True, "minimumThumb": 24, "fixedThumb": True, "stepByRow": True,
                 "parts": {"track": track_node["id"], "thumb": thumb["id"]}, "states": states})
