# Copyright (C) 2026 JKX
"""Academy mission selection, briefing, loadout and results on the centered 640 by 480 menu canvas."""
from __future__ import annotations

import build_retained_screens as ui
from remastered_hud_base import BOUND_TEXT, HudDocument, NOT, S, num, op, play, sel, tr, u


def _mission_document(ident: str, build_layers) -> dict:
    doc = HudDocument(ident)
    white = [1, 1, 1, 1]

    def slot(name: str, size: float = 0) -> dict:
        # Campaign input and the imported menu rectangles share Raven's
        # coordinate system. Convert to retained dp only at this boundary.
        props = {**ui.absolute(left=0, top=0, width=0, height=0), "display": ui.keyword("none")}
        doc.show(name, S(doc.boolean(name + "_visible")))
        for axis, prop in zip("xywh", ("left", "top", "width", "height")):
            length = op("*", u(1), S(doc.number(name + "_" + axis)))
            doc.bind(name + "." + prop, name, prop, length)
            if size and axis == "h":
                doc.bind(name + ".line", name, "line-height", length)
        tint = [S(doc.number(name + "_" + channel, 1)) for channel in "rgba"]
        if name in ("briefingPanel", "helpOuter", "helpInner", "saberRule", "forceRule"):
            props["background-color"] = ui.colour(white)
            if name == "briefingPanel":
                props.update({"border-width": ui.length(u(1)), "box-sizing": ui.keyword("border-box"),
                              "border-color": ui.colour([0, 0, .8, 1])})
            doc.bind(name + ".tint", name, "background-color", tint)
            return ui.group(name, props, [])
        arrow = {"upArrow": "scrollbar_arrow_up_a", "downArrow": "scrollbar_arrow_dwn_a",
                 "scrollTrack": "scrollbar"}.get(name.removesuffix("2"))
        if arrow:
            from scrollbar import menu_paths
            return ui.vector(name, props, menu_paths("jk3", "saber_menu", arrow))
        doc.bind(name + ".tint", name, "color" if size else "image-color", tint)
        if size:
            line = name.startswith(("line", "helpLine"))
            action = ident == "jkx.mission_loadout" and name in ("helpButton", "nextButton")
            right = name == "primary" or (name.startswith("stat") and name != "stat0")
            left = name.startswith("count") or action or line or name.startswith("row") or name in ("planet", "primaryLeft", "backLeft")
            props.update(ui.typeface("lowpixel", u(size), u(size), white))
            props.update({"text-align": ui.keyword("right" if right else "left" if left else "center"), "white-space": ui.keyword("nowrap")})
            if line:
                points = S(doc.number(name + "_size", size))
                doc.bind(name + ".size", name, "font-size", op("*", u(1), points))
            doc.bind(name + ".text", name, "text", S(doc.string(name + "_text")))
            return ui.label(name, BOUND_TEXT, props)
        # Match the two scrolling galaxy layers and the additive Classic overlay.
        if name == "scanlines":
            props["image-blend"] = ui.keyword("additive")
        if name in ("grid", "trim", "scanlines"):
            axis = "image-offset-y" if name == "scanlines" else "image-offset-x"
            period = {"grid": 100000, "trim": 50000, "scanlines": 500000}[name]
            props[axis] = num(0)
            if name == "scanlines":
                props["image-scale-y"] = num(32)
            track = tr(name, axis, [(0, num(0)), (period, num(1 if name == "scanlines" else -1))])
            doc.joins.append(play(doc.timeline(name + "-scroll", period, [track], iterations=0, essential=True)))
        props["image-color"] = ui.colour(white)
        doc.bind(name + ".image", name, "image", S(doc.string(name + "_image")))
        return ui.picture(name, "", props, fit="fill")

    foreground = S(doc.boolean("foreground"))
    layers = [ui.group("mission-base", {**ui.FULL, "display": ui.keyword("block")}, build_layers(slot))]
    doc.show("mission-base", NOT(foreground))
    layers.extend((slot("scanlines"), slot("failure", 12.8), slot("pointer")))
    # Standalone retained documents enter through onInit, without a HUD peer.
    doc.on("onInit", *doc.joins)
    canvas = ui.group("mission-canvas", {
        **ui.absolute(left=ui.length(50, "%"), top=ui.length(50, "%"), width=u(640), height=u(480)),
        "margin-left": ui.length(-u(320)), "margin-top": ui.length(-u(240)),
        "overflow": ui.keyword("hidden"), "display": ui.keyword("block"),
    }, layers)
    root = ui.group("mission-root", {**ui.FULL, "background-color": ui.colour([0, 0, 0, 1])}, [canvas])
    doc.bind("mission.backdrop", "mission-root", "background-color", [0, 0, 0, sel(foreground, 0, 1)])
    return doc.build(root, {"canvas": {"height": u(480), "minWidth": u(640)}})


def _selection_layers(slot) -> list:
    layers = [slot(name) for name in ("background", "grid", "trim", "frame", "panel", "stars", "closeStars",
                                      "planetFrame", "galaxy")]
    layers.extend(slot(f"marker{i}") for i in range(5))
    layers.extend((slot("briefingPanel"), slot("glow"), slot("activeMarker")))
    for i in range(8):
        layers.extend((slot(f"hex{i}"), slot(f"power{i}")))
    layers.extend((slot("title", 16), slot("heading", 16)))
    layers.extend(slot(f"row{i}", 11.2) for i in range(6))
    layers.append(slot("planet", 12.8))
    layers.extend((slot("saberRule"), slot("forceRule"), slot("saberUse", 16), slot("forceUse", 16)))
    layers.extend(slot(f"stat{i}", 12.8) for i in range(22))
    layers.extend(slot(f"count{i}", 12.8) for i in range(1, 22))
    layers.extend(slot(name, 12.8) for name in ("secrets", "nextButton", "backLeft"))
    layers.extend(slot(name, 11.2) for name in ("primary", "primaryLeft"))
    layers.extend(slot(f"line{i}", 12.48) for i in range(16))
    layers.extend(slot(name) for name in ("upArrow", "downArrow", "scrollTrack", "scrollThumb"))
    return layers


def _loadout_layers(slot) -> list:
    layers = [slot("background")]
    for i in range(18):
        layers.extend((slot(f"hex{i}"), slot(f"power{i}")))
    layers.extend((slot("preview"), slot("heading", 12.8), slot("title", 16), slot("glow")))
    layers.extend((slot("backButton", 12.8), slot("nextButton", 16), slot("helpButton", 16)))
    layers.extend(slot(f"line{i}", 12.48) for i in range(16))
    # force_desc and leveltext have independent scroll positions.
    for suffix in ("", "2"):
        layers.extend(slot(name + suffix) for name in ("upArrow", "downArrow", "scrollTrack", "scrollThumb"))
    layers.extend((slot("helpOuter"), slot("helpInner"), slot("helpTitle", 12.8),
                   slot("helpGlow"), slot("helpDone", 12.8)))
    layers.extend(slot(f"helpLine{i}", 12.48) for i in range(16))
    return layers


def mission_select_document() -> dict:
    return _mission_document("jkx.mission_select", _selection_layers)


def mission_loadout_document() -> dict:
    return _mission_document("jkx.mission_loadout", _loadout_layers)
