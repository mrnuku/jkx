# Copyright (C) 2026 JKX
"""JKX extensions to the desktop and touch settings pages."""

from build_retained_screens import FULL, absolute, fit_narrow, keyword, length, walk_nodes
from composition import extend
from retained_controls import controls_document
from retained_game import CROSSHAIRS, game_document
from retained_jedi import campaign_bindings, setup_pages, video_warning
from retained_mp_menus import choice_popup
from retained_settings_page import settings_page_document
from retained_settings_rows import scale_tall
from retained_system import (APPLY_EXIT, DISCARD_LIVE, LIVE, both, choice, gate, listed,
                             op, st, system_document)
from retained_touch import touch_geometry


def _after(table, anchor, *names):
    """Keep JKX fields next to the stock fields they extend in the generated file."""
    additions = {name: table.pop(name) for name in names}
    keys = list(table)
    tail = {name: table.pop(name) for name in keys[keys.index(anchor) + 1:]}
    table.update(additions)
    table.update(tail)


def _insert_appended(items, start, anchor):
    index = next(i for i, item in enumerate(items) if item["id"] == anchor) + 1
    items[index:] = items[start:] + items[index:start]


def _settings():
    page = settings_page_document()
    page["state"] = {"jk.setup": {"type": "number", "initial": 0}, **page["state"]}
    doc = extend(page)
    root = page["root"]
    root["children"] = setup_pages(doc, root["children"])
    # The native nodes have already been fitted. A second traversal of
    # those would transform bottom-band coordinates twice.
    added = [node for node in root["children"] if node["id"] != "jk-native"]
    fit_narrow(doc.build({"children": added}))
    return page


def _controls():
    page = controls_document()
    doc = extend(page)
    campaign_bindings(doc, page["root"])
    page["detail"] = doc.detail
    return page


def _game(touch=False):
    page = game_document(touch=touch)
    page["state"]["game.crosshairCount"] = {"type": "number", "initial": CROSSHAIRS}
    _after(page["state"], "game.gunPosition", "game.crosshairCount")
    row = next(node for node in walk_nodes(page["root"]) if node["id"] == "game_crosshair")
    row["control"]["maximumValue"] = st("game.crosshairCount")
    _after(row["control"], "parts", "maximumValue")
    # Keep the fitted frame and navigation. Use the same autonyms and
    # indices as Classic setup, including Korean, Japanese and Chinese.
    nodes = {node["id"]: node for node in walk_nodes(page["root"])}
    entries = [(f"#str_{989910 + i}", i) for i in range(15)]
    popup, options = choice_popup("game_language", entries, nodes["game_language-popup"]["properties"]["width"]["value"])
    nodes["game_language"]["control"]["options"] = options
    content = nodes["game_language-content"]
    content["children"] = next(n["children"] for n in walk_nodes(popup) if n["id"] == content["id"])
    if not touch:
        scale_tall(extend(page), content)
    return page


def _budget(doc, nodes, touch):
    # Follow the localized value column and popup geometry of the adjacent
    # interface choices. The touch builder collapses both columns into one flow.
    name = "settings_enhancement_budget"
    x = nodes["settings_ui_scale-value"]["properties"]["left"]["value"]
    for key, kind, initial in (("jkx_enhancementAvailable", "boolean", False),
                               ("fs_game", "string", ""), ("jkx_enhancementBudget", "number", 0)):
        doc.state["cvar." + key] = {"type": kind, "initial": initial, "cvar": key}
    doc.actions["set.jkx_enhancementBudget"] = {
        "operation": "settings.player.set", "input": "number",
        "arguments": {"cvar": "jkx_enhancementBudget", "value": {"input": "value"}}}
    _after(doc.state, "cvar.r_md5Subdivision", "cvar.jkx_enhancementAvailable", "cvar.fs_game",
           "cvar.jkx_enhancementBudget")
    _after(doc.actions, "set.r_md5Subdivision", "set.jkx_enhancementBudget")
    bindings, timelines = len(doc.bindings), len(doc.timelines.items)
    row = choice(doc, name, "#str_234253", x, "set.jkx_enhancementBudget",
                 st("cvar.jkx_enhancementBudget"), listed("#str_234254", (0, 1, 2)))
    shown = both(st("cvar.jkx_enhancementAvailable"), op("==", st("cvar.fs_game"), "jkx"))
    gate(doc, name, both(LIVE, shown))
    doc.bind(name + ".display", name, "display", op("select", shown, "block", "none"))
    _insert_appended(doc.bindings, bindings, "settings_md5_subdivision.opacity")
    _insert_appended(doc.timelines.items, timelines, "settings_md5_subdivision.focus")
    if touch:
        source = nodes["settings_ui_scale"]["properties"]
        for key in ("margin-left", "margin-right", "margin-bottom", "max-width"):
            row["properties"][key] = source[key]
        nodes["settings-graphics-flow"]["children"].append(row)
    else:
        nodes["settings-graphics-column-1"]["children"].append(row)
        bindings = len(doc.bindings)
        scale_tall(doc, row)
        _insert_appended(doc.bindings, bindings, "tall.interface-fit-note.line-height")
        enabled = next(b for b in doc.bindings if b["id"] == name + ".enabled")
        enabled["value"] = both(op("==", st("page.tab"), 0), enabled["value"])
        # The final two rows of the left column now point across to Budget.
        for ident in ("settings_renderer", "settings_restart_renderer"):
            nodes[ident]["control"]["navigation"]["right"] = name
        last = nodes["settings_reset_sizes"]["control"]["navigation"]
        row["control"]["navigation"] = {"down": last["down"], "up": "settings_reset_sizes",
                                         "left": "settings_renderer", "right": name}
        last["down"] = name


def _touch_warning(modal):
    # No canvas on touch. Keep the original localized warning, button art,
    # dismissal and validation, with stacked actions in a scrollable card.
    modal["properties"]["overflow"] = keyword("auto")
    prefix = modal["id"]
    nodes = {n["id"].removeprefix(prefix): n["properties"] for n in walk_nodes(modal)}
    nodes["-frame"].clear()
    nodes["-frame"].update({"position": keyword("relative"), "max-width": length(100, "%"),
                            "width": length(336), "height": length(400),
                            "margin-left": keyword("auto"), "margin-right": keyword("auto")})
    nodes["-box"].update(FULL)
    for key, top, height in (("-strip", 16, 28), ("0", 16, 28), ("1", 50, 72), ("2", 124, 72),
                             ("-discard", 202, 52), ("-applyExit", 260, 52), ("4", 322, 60), ("6", 322, 60)):
        nodes[key].update(absolute(left=14, top=top, right=14, height=height))
        nodes[key].pop("width")
    for i in range(7):
        nodes[str(i)].update({"font-size": length(16), "line-height": length(20),
                              "white-space": keyword("normal")})
    for key in ("3", "5"):
        nodes[key]["margin-top"] = length(14)


def _system(touch=False):
    page = system_document(touch=touch)
    doc = extend(page)
    nodes = {node["id"]: node for node in walk_nodes(page["root"])}
    _budget(doc, nodes, touch)
    doc.state["jk.setup"] = {"type": "number", "initial": 0}
    doc.state["jk.more"] = {"type": "boolean", "initial": False}
    discard = next(b for b in doc.bindings if b["id"] == "discard-panel.display")
    discard["value"]["args"][0] = both(DISCARD_LIVE, op("==", st("jk.setup"), 0))
    panels = page["root"]["children"]
    after = next(i for i, node in enumerate(panels) if node["id"] == "discard-panel") + 1
    bindings, timelines = len(doc.bindings), len(doc.timelines.items)
    warnings = video_warning(doc, DISCARD_LIVE, APPLY_EXIT)
    _after(doc.state, "cvar.r_decalSurfaceResponse" if touch else "view.text", "jk.setup", "jk.more", "jk.warningHint")
    _insert_appended(doc.bindings, bindings, "discard-panel.display")
    _insert_appended(doc.timelines.items, timelines, "discard_body_scrollbar.pressed")
    if touch:
        for modal in warnings:
            _touch_warning(modal)
    else:
        # fit_narrow anchors the warning buttons below the settings viewport.
        # Recover its unfitted height from the upstream top and bottom insets.
        viewport = nodes["settings-graphics-rows"]
        props = viewport["properties"]
        height = page["canvas"]["height"] - props["top"]["value"] - props["bottom"]["value"]
        bounds = {"id": viewport["id"], "properties": {"top": props["top"], "height": length(height)}}
        fit_narrow(doc.build({"children": [bounds, *warnings]}), pages=True, stretch=(bounds["id"],))
    panels[after:after] = warnings
    page["detail"] = doc.detail
    doc.events["onActivate"].append({"op": "if", "condition": st("jk.more"),
                                     "then": [{"op": "call", "event": "tab_image"}]})
    return page


def documents():
    result = {"settings": _settings(), "controls": _controls(), "system": _system(), "game": _game()}
    with touch_geometry():
        result.update(touch_game=_game(touch=True), touch_system=_system(touch=True))
    return result
