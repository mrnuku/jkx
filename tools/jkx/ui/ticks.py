# Copyright (C) 2026 JKX
"""Editable vector ticks on the Classic 640 Ã— 480 canvas."""
import build_retained_screens as ui
from labels import classic_label
from remastered_hud_base import S, op, sel, u


def map_progress(doc, variant):
    """Use the same rail for the map and its optional PBR pass."""
    doc.state["jk.pbrFraction"] = {"type": "number", "initial": -1}
    active = op(">=", S("jk.pbrFraction"), 0)
    fraction = sel(active, S("jk.pbrFraction"), S("map_loading"))
    bar = loading_bar(doc, "loading", loading_stage(fraction), variant)
    # Keep both rows beside the rail, below the Force icons and MP details.
    top = 443 if variant == "jk3sp" else 448
    labels = []
    for key, x, y in (("jk.pbrCount", 2, 0), ("jk.pbrHits", 2, 15),
                      ("jk.pbrTime", 530, 0), ("jk.pbrSkip", 530, 15)):
        ident = key.replace(".", "-")
        skip = key == "jk.pbrSkip"
        label = classic_label(ident, "#str_990004" if skip else "#str_230007",
                              (x, top + y, 108, 15), u(11), [.75, .95, 1, 1])
        if not skip:
            doc.state[key] = {"type": "string", "initial": ""}
            doc.bind(ident + ".text", ident, "text", S(key))
        labels.append(label)
    detail = ui.group("pbr-detail", {**ui.FULL, "display": ui.keyword("none")}, labels)
    doc.bind("pbr-detail.show", "pbr-detail", "display", sel(active, "block", "none"))
    return ui.group("map-progress", dict(ui.FULL), [bar, detail])


def loading_stage(fraction):
    """Adapt JKX map_loading to completed loading stages when no stage is supplied."""
    return op("floor", op("*", op("clamp", fraction, 0, 1), 9))


def tick_width(stage, count, step):
    """An integer number of complete ticks, including a legal empty state."""
    if count <= 0 or step <= 0:
        raise ValueError("Tick count and step must be positive")
    return op("*", op("floor", op("clamp", stage, 0, count)), step)


def _strip(name, bounds, profile, fade=()):
    # Both games' shaders/gfx.shader use GL_ONE, GL_ONE. The central line
    # stretches over the entire filled width, with no gaps between ticks.
    end = {"fraction": 1}
    quad = [(0, 0), (end, 0), (end, end), (0, end)]
    glow = ui.linear((0, 0), (0, end), [(i / (len(profile) - 1), ui.rgb(rgb)) for i, rgb in enumerate(profile)])
    node = ui.vector(name, bounds, [ui.path("light", quad, fill=glow, blend="additive")])
    if fade:
        mask = ui.linear((0, 0), (end, 0), [(x, [1, 1, 1, alpha]) for x, alpha in fade])
        node["mask"] = {"paths": [ui.path("edge", quad, fill=mask)]}
    return node


def loading_bar(doc, name, stage, variant, *, scale=1.5):
    """CG_LoadBar in the four cg_info files. Bind a stage expression, 0..9.

    cg_main advances the stage as resources register. No elapsed-time tween.
    The caller owns visibility, including the two SP loading-screen branches.
    """
    top = {"jk2sp": 448, "jk2mp": 448, "jk3sp": 443, "jk3mp": 448}[variant]
    if scale <= 0:
        raise ValueError("Canvas scale must be positive")

    def rect(x, y, w, h):
        return ui.absolute(x * scale, y * scale, w * scale, h * scale)

    # Vertical colour stops from gfx/hud/mp_levelload and load_tick2.
    # load_tick_cap rolls off horizontally too. Negative width on the
    # left in CG_DrawPic reverses that fade, leaving the seam at full light.
    surround = ("#000000", "#01040d", "#001437", "#022e75", "#00388b",
                "#012967", "#000f29", "#010207", "#000000")
    line = ("#010506", "#0e2223", "#2f6361", "#4aa4a4", "#63cbca",
            "#44908e", "#1f4747", "#091416", "#000403")
    edge = ((0, 1), (.375, .96), (.625, .64), (.875, .21), (1, .17))
    background = _strip(name + "-rail", rect(0, 0, 416, 32), surround,
                        ((0, 0), (.02, .44), (.05, 1), (.95, 1), (.98, .44), (1, 0)))
    left = _strip(name + "-start", rect(20, 12, 8, 8), line,
                  [(1 - x, alpha) for x, alpha in reversed(edge)])
    fill = _strip(name + "-fill", rect(28, 12, 0, 8), line)
    right = _strip(name + "-end", rect(28, 12, 8, 8), line, edge)
    fill["properties"]["display"] = ui.keyword("none")
    width = tick_width(stage, 9, 40 * scale)
    doc.bind(name + ".width", fill["id"], "width", width)
    doc.bind(name + ".show", fill["id"], "display", sel(op(">", width, 0), "block", "none"))
    doc.bind(name + ".end", right["id"], "left", op("+", 28 * scale, width))
    return ui.group(name, {**rect(112, top, 416, 32), "pointer-events": ui.keyword("none"),
                           "overflow": ui.keyword("hidden")}, [background, left, fill, right])
