# Copyright (C) 2026 JKX
"""Classic dials and indicators in the HUD's 640 by 480 coordinate space."""
import build_retained_screens as ui
from panels import rect
from remastered_hud_base import op, rgb, sel, stroke, u


def battery_indicator(ident):
    # CG_DrawBatteryCharge uses the same bolt in both titles. Its original
    # 64x128 canvas is deliberately widened to 24x32 on the HUD.
    bolt = [(u(x * 24 / 64), u(y * 32 / 128)) for x, y in (
        (27, 5), (24, 19), (36, 18), (26, 61), (58, 49), (20, 124),
        (40, 67), (6, 74), (28, 25), (13, 27))]
    return ui.vector(ident, rect(605, 295, 24, 32), [
        ui.path("glow", bolt, stroke=stroke(rgb("#b39208", .2), u(2.6), join="round")),
        ui.path("bolt", bolt, fill=ui.solid(rgb("#fefc1e", .74)),
                stroke=stroke(rgb("#e6bc12", .3), u(1.2), join="round"))])


# JK2SP/MP cg_main forceTicPos. The second half mirrors the first about
# x=40. Negative widths reverse the local texture axis around the given x.
OUTCAST_HALF = (
    (11, 41, 20, 10), (12, 45, 20, 10), (14, 49, 20, 10), (17, 52, 20, 10),
    (22, 55, 10, 10), (28, 57, 10, 20), (34, 59, 10, 10),
)

# Hand-drawn silhouettes of the seven flat cyan force_tick masks. Keep
# the transparent margins in the design grid (16 units per 10 HUD units).
_OUTLINES = (
    ((1, 0), (18, 0), (18, 5), (2, 8)),
    ((2, 3), (17, 0), (18, 5), (4, 11)),
    ((2, 7), (16, 0), (19, 4), (6, 14)),
    ((2, 11), (14, 0), (18, 4), (8, 16)),
    ((2, 12), (12, 0), (16, 3), (8, 16)),
    ((1, 15), (7, 0), (12, 2), (8, 17)),
    ((0, 15), (3, 0), (9, 0), (9, 16)),
)

# Academy ui/hud.menu, relative to the signed righthud origin (640,368).
# These four beveled, shaded pieces remain native converted artwork.
ACADEMY_TICS = ((-65, -5), (-89, 4), (-109, 24), (-119, 48))


def _level(fraction, count, drawn):
    # CG_DrawForcePower fills backwards and fades just the partial segment.
    return op("max", 0, op("min", 1, op("-", op("*", fraction, count), drawn)))


def force_gauge(doc, ident, variant, fraction, *, glow=1, warning=False):
    """Return a non-interactive group for a bottom-right anchored HUD.

    The caller owns visibility, reserve fraction and pulse timing. Pass the
    computed SP overcharge glow and Academy warning flag as binding inputs.
    """
    children = []
    if variant in ("jk2sp", "jk2mp"):
        size = 80
        # ClassicTicks scales RGB, leaving an opaque black tic when empty.
        # Paint each dark silhouette immediately below its lit counterpart.
        for drawn in range(14):
            index = drawn if drawn < 7 else 13 - drawn
            x, y, width, height = OUTCAST_HALF[index]
            if drawn < 7:
                x, width = size - x, -width
            points = [(u(abs(width) - a / 1.6 if width < 0 else a / 1.6), u(b / 1.6))
                      for a, b in _OUTLINES[index]]
            level = _level(fraction, 14, drawn)
            if variant == "jk2sp":
                level = sel(op(">", fraction, 1), glow, op("*", .75, level))
            key = f"{ident}-tic{14 - drawn}"
            for suffix, color in (("-base", "#000000"), ("", "#5AC7FF")):
                path = ui.path("face", points, fill=ui.solid(ui.rgb(color)))
                props = ui.absolute(left=u(min(x, x + width)), top=u(y), width=u(abs(width)), height=u(height))
                if not suffix:
                    props["opacity"] = ui.number(0)
                    doc.bind(key + ".light", key, "opacity", level)
                children.append(ui.vector(key + suffix, props, [path]))
    elif variant in ("jk3sp", "jk3mp"):
        size = 112
        light = sel(op(">", fraction, 1), glow, 1) if variant == "jk3sp" else 1
        warning_light = sel(warning, 0, 1)
        if variant == "jk3sp":
            warning_light = sel(op(">", fraction, 1), glow, warning_light)
        for drawn, (x, y) in enumerate(reversed(ACADEMY_TICS)):
            number = 4 - drawn
            key = f"{ident}-tic{number}"
            props = ui.absolute(left=u(size + x), top=u(y), width=u(56), height=u(56))
            props["image-color"] = ui.colour([1, 1, 1, 0])
            doc.bind(key + ".tint", key, "image-color", [light, warning_light, warning_light, _level(fraction, 4, drawn)])
            children.append(ui.picture(key, f"q4-decl/jk3/classic/force_tic_{number}", props, fit="fill"))
    else:
        raise ValueError(f"Unknown JKX variant {variant}")
    frame = ui.absolute(right=0, bottom=0, width=u(size), height=u(size))
    frame["pointer-events"] = ui.keyword("none")
    return ui.group(ident, frame, children)
