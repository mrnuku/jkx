# Copyright (C) 2026 JKX
from build_retained_screens import FULL, absolute, group, keyword, number, picture
from retained_join_game import _sel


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
