# Copyright (C) 2026 JKX
"""PC Item_Slider_Paint geometry in the original menu/new coordinate space."""
import build_retained_screens as ui
from retained_join_game import _sel


def _shape(thumb, tint, blend="normal"):
    def polygon(key, rgb, points):
        ink = [c * factor for c, factor in zip(ui.rgb(rgb), tint)]
        coords = [({"fraction": x / (16 if thumb else 128)}, {"fraction": y / 16}) for x, y in points]
        return ui.path(key, coords, fill=ui.solid(ink), blend=blend)

    if thumb:
        # The six illuminated columns occupy the centre of a 16-wide image.
        for x in (5, 7, 9):
            yield polygon(f"bar{x}", "#b8ffff" if x == 7 else "#003be5",
                          [(x, 0), (x+2, 0), (x+2, 16), (x, 16)])
        return

    rim = polygon("rim", "#004ea1", [(0, 0), (128, 0), (128, 16), (0, 16)])
    inner = polygon("hole", "#004ea1", [(1, 1), (127, 1), (127, 15), (1, 15)])
    rim["commands"].extend({**c, "id": "inside-" + c["id"]} for c in inner["commands"])
    rim["fillRule"] = "evenodd"
    yield rim
    # Short divisions alternate with full-length marks every 32 units.
    for x in range(0, 129, 16):
        size = 1.875 if x % 32 else 2.875
        lo, hi = max(1, x-size), min(127, x+size)
        peak = min(hi, max(lo, x))
        for y, sign in ((1, 1), (15, -1)):
            yield polygon(f"tick{x}-{y}", "#001131", [(lo, y), (hi, y), (peak, y+sign*(size-abs(peak-x)))])


def slider_part(name, props, thumb, doc, *, show=None, focus=None, academy=False):
    if show is not None:
        props = {**props, "display": ui.keyword("none")}
        doc.bind(name + ".visible", name, "display", _sel(show, "block", "none"))
    white = [1, 1, 1, 1]
    if focus is None:
        return ui.vector(name, props, list(_shape(thumb, white)))
    # Item_Slider_Paint pulses both RGB and alpha. With premultiplied
    # vertices, attenuate the background by p and add the colour at p*p.
    pulse = {"state": "focusPulse"}
    idle = [.615, .615, .956, 1] if academy else white
    layers = []
    for part, tint, blend, opacity in (
        ("idle", idle, "normal", _sel(focus, 0, 1)),
        ("cover", [0, 0, 0, 1], "normal", _sel(focus, pulse, 0)),
        ("light", white, "additive", _sel(focus, {"op": "*", "args": [pulse, pulse]}, 0)),
    ):
        key = name + "-" + part
        doc.bind(key + ".pulse", key, "opacity", opacity)
        layers.append(ui.vector(key, {**ui.FULL, "opacity": ui.number(0), "pointer-events": ui.keyword("none")},
                                list(_shape(thumb, tint, blend))))
    return ui.group(name, props, layers)
