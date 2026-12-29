# Copyright (C) 2026 JKX
"""Academy ui/hud.menu, CG_DrawHUD left and right instrument clusters."""
import build_retained_screens as ui
from digits import digits
from panels import artwork, rect
from status_scores import arena_score
from remastered_hud_base import HudDocument, NOT, S, anchor, op, rgb, stroke, svg_path, u


def document():
    doc = HudDocument("jkx.status_academy")
    for key in ("hud.left", "hud.right", "hud.bottom"):
        doc.number(key)
    doc.number("hud.scale", 1)

    def tint(key):
        return [S(doc.number(f"{key}{axis}", 1)) for axis in range(3)]

    team = tint("tint")

    def frame(name, box):
        node = artwork(name, "q4-decl/jk3/classic/hudleft", box)
        node["properties"]["image-color"] = ui.colour([1, 1, 1, 1])
        doc.bind(name + ".tint", name, "image-color", [*team, 1])
        return node

    def meter(name, positions, size, amount, color):
        # The menu numbers its textured sectors from top to bottom,
        # CG_DrawHUD fills them from tic4 toward tic1.
        result = []
        for i in range(4, 0, -1):
            key = f"{name}_tic{i}"
            x, y = positions[i - 1]
            node = artwork(key, f"q4-decl/jk3/classic/{name}_tic_{i}", (x, y, size, size))
            alpha = S(doc.number(key))
            channels = tint("strength") if name == "force" else team
            node["properties"]["image-color"] = ui.colour([1, 1, 1, 0])
            doc.bind(key + ".tint", key, "image-color", [*channels, alpha])
            result.append(node)
        value = S(doc.number(name))
        ink = [S(doc.number(f"{name}Ink{axis}", c)) for axis, c in enumerate(color)]
        field = digits(doc, name + "-value", (amount, 466, 6, 12), value, [*ink, 1])
        if name == "ammo":
            infinite = S(doc.boolean("infinite"))
            field["properties"]["display"] = ui.keyword("block")
            doc.show(field["id"], NOT(infinite))
            for i in range(2):
                key = f"dash-{i}"
                props = {**rect(565 + 7 * i, 460, 5, 2), "display": ui.keyword("none"),
                         "background-color": ui.colour([1, 1, 1, 1])}
                result.append(ui.group(key, props))
                doc.bind(key + ".ink", key, "background-color", [*ink, 1])
                doc.show(key, infinite)
        result.append(field)
        if name in ("force", "ammo"):
            doc.show(name, S(doc.boolean(name + "Visible")))
        return ui.group(name, {**rect(0, 0, 640, 480), "display": ui.keyword("block")}, result)

    left = [frame("lefthud", (0, 368, 112, 112)),
            meter("armor", ((9, 362), (34, 371), (54, 392), (63, 416)), 56, 85, (0, .613, .097)),
            meter("health", ((20, 392), (38, 401), (52, 415), (60, 433)), 28, 59, (.835, .015, .015))]
    # righthud uses a signed width of -112 in the menu.
    mirror = frame("righthud", (528, 368, 112, 112))
    mirror["properties"]["transform"] = ui.transform(sx=-1)
    right = [mirror,
             meter("force", ((575, 363), (551, 372), (531, 392), (521, 416)), 56, 531, (.359, .524, .722)),
             meter("ammo", ((592, 393), (574, 401), (560, 415), (552, 433)), 28, 557, (1, .658, .062))]
    style = S(doc.number("style", -1))
    for index, (name, box, curve, color) in enumerate((
        ("fast", (555, 437, 24, 24), "M5.5 20Q7 11 11 4", "#0088FF"),
        ("medium", (570, 411, 26, 26), "M6 19Q12 11 20 6", "#FFE000"),
        ("strong", (591, 392, 26, 26), "M4 13Q12 9 21 8", "#FF0000"),
    )):
        paths = [svg_path(f"arc{i}", curve, stroke=stroke(rgb("#ffffff", alpha), u(width), cap="round"))
                 for i, (width, alpha) in enumerate(((7, .07), (5, .15), (3.4, .38), (2.1, 1)))]
        right.append(ui.group(name, {**rect(*box), "display": ui.keyword("none"),
                                     "background-color": ui.colour(rgb(color))}, mask={"paths": paths}))
        doc.bind(name + ".ink", name, "background-color",
                 [op("*", channel, value) for channel, value in zip(team, rgb(color))] + [1])
        doc.show(name, op("==", style, index))
    right.extend(arena_score(doc, academy=True))
    meters = ui.group("meters", {**ui.FULL, "display": ui.keyword("block")},
                      [anchor(doc, "bl", left), anchor(doc, "br", right)])
    doc.show("meters", S(doc.boolean("meters")))
    pickup = ui.picture("pickup", "", rect(573, 320, 48, 48), fit="fill")
    doc.bind("pickup.image", "pickup", "image", S(doc.string("pickupImage")))
    battery = artwork("battery", "q4-decl/jk3/classic/battery", (605, 295, 24, 32))
    for image in (pickup, battery):
        key = image["id"]
        image["properties"]["opacity"] = ui.number(0)
        doc.bind(key + ".alpha", key, "opacity", S(doc.number(key + "Alpha")))
    notices = anchor(doc, "br", [pickup, battery], ident="notifications")
    return doc.build(ui.group("academy-status", {**ui.FULL, "pointer-events": ui.keyword("none")},
                              [meters, notices]))
