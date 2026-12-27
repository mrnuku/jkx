"""Academy mission selection on the original centered 640 by 480 menu canvas."""
from __future__ import annotations

import build_retained_screens as ui
from remastered_hud_base import BOUND_TEXT, HudDocument, S, num, op, play, tr, u


def mission_select_document() -> dict:
    doc = HudDocument("jkx.mission_select")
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
        doc.bind(name + ".tint", name, "color" if size else "image-color", tint)
        if size:
            align = "left" if name.startswith("row") or name == "planet" else "center"
            props.update(ui.typeface("lowpixel", u(size), u(size), white))
            props.update({"text-align": ui.keyword(align), "white-space": ui.keyword("nowrap")})
            doc.bind(name + ".text", name, "text", S(doc.string(name + "_text")))
            return ui.label(name, BOUND_TEXT, props)
        # Match the two scrolling galaxy layers and the additive Classic overlay.
        if name in ("glow", "scanlines"):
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

    layers = [slot(name) for name in ("background", "grid", "trim", "frame", "panel", "stars", "galaxy", "closeStars")]
    layers.extend(slot(f"marker{i}") for i in range(5))
    layers.extend((slot("glow"), slot("activeMarker"), slot("title", 16), slot("heading", 16)))
    layers.extend(slot(f"row{i}", 11.2) for i in range(6))
    layers.extend((slot("planet", 12.8), slot("scanlines"), slot("failure", 12.8), slot("pointer")))

    canvas = ui.group("mission-canvas", {
        **ui.absolute(left=ui.length(50, "%"), top=ui.length(50, "%"), width=u(640), height=u(480)),
        "margin-left": ui.length(-u(320)), "margin-top": ui.length(-u(240)),
        "overflow": ui.keyword("hidden"), "display": ui.keyword("block"),
    }, layers)
    root = ui.group("mission-root", {**ui.FULL, "background-color": ui.colour([0, 0, 0, 1])}, [canvas])
    return doc.build(root, {"canvas": {"height": u(480), "minWidth": u(640)}})
