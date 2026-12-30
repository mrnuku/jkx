# Copyright (C) 2026 JKX
"""Verify the retained CG_LoadBar and selector geometry and progress contract without a game install."""
import math
import operator
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools/jkx/ui"), str(ROOT / "tools/ui")]
import build_retained_screens as ui
from jkx_controls import controls_document, siege_document
from jkx_network import network_document
import status_center
import status_chat
import status_damage
import status_duel
import status_network
import status_powers
import status_radar
import status_scores
import status_siege
import status_messages
import status_optics
import status_standings
import status_team
import status_target
import status_view
import status_vehicle
from status_selector import document as selector_document
from ticks import loading_bar, loading_stage, tick_width


def evaluate(expr, value):
    if not isinstance(expr, dict):
        return expr
    if expr == {"state": "progress"}:
        return value
    if "state" in expr:
        return value[expr["state"]]
    ops = {"max": max, "min": min, "==": operator.eq, "/": operator.truediv, "<": operator.lt, "!": operator.not_, "&&": operator.and_, "!=": operator.ne, ">=": operator.ge,
           "-": operator.sub, "+": operator.add, "*": operator.mul, ">": operator.gt, "floor": math.floor,
           "select": lambda test, a, b: a if test else b, "clamp": lambda v, lo, hi: min(hi, max(lo, v))}
    return ops[expr["op"]](*(evaluate(arg, value) for arg in expr["args"]))


class MatchPanels(unittest.TestCase):
    def test_scaled_instruments(self):
        vehicles = status_vehicle.document()
        fields = {b["id"]: b["value"] for b in vehicles["bindings"]}
        selectors = {b["id"]: b["value"] for b in selector_document()["bindings"]}
        anchors = {node["id"]: node for node in vehicles["root"]["children"]}
        self.assertIn("reticle", [n["id"] for n in anchors["anchor-cc"]["children"]])
        self.assertIn("atst_dam", [n["id"] for n in anchors["anchor-bl"]["children"]])
        for width in (960, 1280, 1680):
            for scale in (.5, 1, 1.4, 2):
                state = {"hud.width": width, "hud.scale": scale, "page": "walker"}
                self.assertEqual([evaluate(x, state) for x in fields["anchor-cc.scale"]], [0, 0, 1, 1, 0])
                dial = evaluate(fields["anchor-bl.scale"][2], state)
                self.assertEqual(dial, evaluate(fields["anchor-bc.scale"][2], state))
                self.assertLessEqual(2 * 1.5 * (105 + 120) * dial, width + .001)
                for academy in (False, True):
                    state["jk.academy"] = academy
                    strip = evaluate(selectors["anchor-bc.scale"][2], state)
                    self.assertLessEqual(strip, scale)
                    self.assertLessEqual(1.5 * (428 * strip + 2 * (112 if academy else 90) * scale), width + .001)

    def test_force_cost_rings(self):
        from jkx_player_setup import force_allocation_document

        page = force_allocation_document()
        fields = {b["id"]: b["value"] for b in page["bindings"]}
        cells = [node for node in page["root"]["children"] if node["id"].startswith("rank_")]
        self.assertEqual(len(cells), 39)
        for node in cells:
            key = node["id"]
            self.assertEqual([child["type"] for child in node["children"]], ["vector", "vector", "text"])
            for child in node["children"][:2]:
                self.assertEqual(child["paths"][0]["blend"], "additive")
            for unit in (.75, 1, 1.1):
                step = int(key.split("_")[-1])
                x = 320 + unit * (450 + 20 * step - 320)
                self.assertAlmostEqual(evaluate(fields[key + ".left"], {"unit": unit}) * 6.4, x)
            for cost, filled, ink in (("0", True, .18), ("1", True, .35), ("8", False, 1)):
                state = {key + "_cost": cost, key + "_filled": filled, key + "_tint": .2}
                self.assertEqual(evaluate(fields[key + ".cost"], state), cost)
                self.assertEqual(evaluate(fields[key + "-disc.show"]["args"][0], state), filled)
                self.assertEqual(evaluate(fields[key + ".ink"][0], state), ink)
                self.assertEqual(evaluate(fields[key + ".tint"], state), .2)

    def test_pause_shadow_tracks_size_and_focus(self):
        bindings = {b["id"]: b["value"] for b in controls_document()["bindings"]}
        for role in ("pause0", "pause7", "pause11"):
            key = "label." + role
            shadow = "campaign-" + role + "-shadow"
            for size, offset in ((16, 1), (24, 2)):
                state = {key + ".size": size, key + ".y": 2, key + ".ink3": .65}
                self.assertAlmostEqual(evaluate(bindings[shadow + ".top"], state), (2 + offset) * 100 / 480)
                self.assertEqual(evaluate(bindings[shadow + ".ink"][3], state), .65)
                self.assertEqual(bindings[shadow + ".text"], bindings["campaign-" + role + ".text"])

    def test_rank_gap_clears_network_graph(self):
        fields = {b["id"]: b["value"] for b in status_standings.document()["bindings"]}
        for scale in (.5, 1, 1.5, 2):
            state = {"hud.scale": scale, "gapScale": scale, "graph": False, "dialHeight": 0}
            top = evaluate(fields["gapRow.top"], state)
            self.assertAlmostEqual(top, 1.5 * (480 - 107.5 * scale))
            state["graph"] = True
            raised = evaluate(fields["gapRow.top"], state)
            self.assertLessEqual(raised, top)
            self.assertLess(raised + 1.5 * (15 * scale + 1), 336 * 1.5)

    def test_lagometer_and_figures_follow_scaled_dial(self):
        art, chart, ranks = ({b["id"]: b["value"] for b in make()["bindings"]}
                             for make in (network_document, status_network.document, status_standings.document))
        for dial in (0, 80, 117):
            for scale in (.5, 1, 1.3, 1.5, 2):
                state = {"hud.scale": scale, "dialHeight": dial * scale, "graph": True, "gapScale": scale}
                top = evaluate(art["lag.top"], state) * 4.8
                self.assertAlmostEqual(top, min(336, 480 - dial * scale - 52))
                self.assertAlmostEqual(336 + evaluate(chart["chart.top"], state) * 4.8, top)
                figures = evaluate(chart["figures.top"], state) / 1.5
                self.assertLessEqual(figures + 15 * scale, top + 48 + 1e-5)
                self.assertLess(evaluate(ranks["gapRow.top"], state) / 1.5 + 15 * scale + 1, top)

    def test_localized_cell_sizes(self):
        # A long status fits its own cell without shrinking the next score.
        fields = {b["id"]: b["value"] for b in status_scores.document()["bindings"]}
        state = {"row0_scoreSize": 10, "row1_scoreSize": 18}
        for layer in ("shadow", "label"):
            for prop in ("font-size", "line-height"):
                self.assertEqual(evaluate(fields[f"row0_score-{layer}.{prop}"], state), 15)
                self.assertEqual(evaluate(fields[f"row1_score-{layer}.{prop}"], state), 27)
        for options, key in (({}, "class0"), ({"objectives": True}, "goalLine0"),
                             ({"briefing": True}, "caption0")):
            page = siege_document(**options)
            fields = {b["id"]: b["value"] for b in page["bindings"]}
            for layer in ("caption", "shadow"):
                self.assertEqual(evaluate(fields[f"{key}-{layer}.size"], {key + "Size": 12}), 18)

    def test_siege_headings(self):
        common = (("objectives", 19, 6, 296, 15.3, "center"), ("goalTitle", 7, 378, 300, 14, "right"))
        team = (("joinTitle", 324, 29, 300, 11.9, "left"), ("classTitle", 324, 132, 300, 11.9, "left"))
        briefing = (("objectives", 135, 47, 390, 15.3, "center"), ("briefTitle0", 31, 81, 194, 16, "left"),
                    ("briefTitle1", 31, 189, 194, 16, "left"))
        for options, expected in (({}, common + team), ({"objectives": True}, common), ({"briefing": True}, briefing)):
            doc = siege_document(**options)
            nodes = {node["id"]: node["properties"] for node in doc["root"]["children"]}
            fields = {b["id"]: b["value"] for b in doc["bindings"]}
            for key, x, y, width, height, align in expected:
                name = key + "-caption"
                props = nodes[name]
                self.assertNotIn(key + "-shadow", nodes)
                self.assertEqual(fields[name + ".text"], {"state": key})
                self.assertEqual(evaluate(fields[name + ".size"], {key + "Size": 10}), 15)
                self.assertEqual(props["text-align"], ui.keyword(align))
                for prop, extent, value in (("left", 640, x), ("top", 480, y), ("width", 640, width), ("height", 480, height)):
                    self.assertAlmostEqual(props[prop]["value"] * extent / 100, value, delta=.004)

    def test_adapter_state(self):
        for make in (status_duel.document, status_network.document, status_powers.document,
                     status_radar.document, status_scores.document, status_siege.document, status_team.document,
                     status_center.document, status_chat.document, status_damage.document,
                     status_standings.document, status_standings.notices):
            page = make()
            with self.subTest(document=page["id"]):
                keys = [key.lower() for key in page["state"]]
                self.assertNotIn("name", keys)
                self.assertEqual(len(keys), len(set(keys)))

    def test_messages_and_standings(self):
        for make in (status_center.document, status_chat.document):
            fields = {b["id"]: b["value"] for b in make()["bindings"]}
            for count, display in ((4, "block"), (1, "none")):
                self.assertEqual(evaluate(fields["row3.show"], {"rowCount": count}), display)
            self.assertEqual(evaluate(fields["row0-runs.alpha"], {"row0fade": .5}), .5)
        fields = {b["id"]: b["value"] for b in status_standings.notices()["bindings"]}
        for academy, height in ((True, 11.7), (False, 15)):
            state = {"hud.scale": 1.5, "academy": academy, "chat3Scale": 1}
            self.assertAlmostEqual(evaluate(fields["chat3Row.top"], state), 1.5 * (480 - 118 * 1.5 - height / 2))
        for kind in ("chat", "feed"):
            for scale in (.5, 1, 1.5, 2):
                state = {"hud.scale": scale, "academy": False, kind + "0Scale": scale, kind + "1Scale": scale}
                first = evaluate(fields[kind + "0Row.top"], state)
                second = evaluate(fields[kind + "1Row.top"], state)
                self.assertAlmostEqual(second - first, 1.5 * 16 * scale)

    def test_flag_layers(self):
        fields = {b["id"]: b["value"] for b in status_team.document()["bindings"]}
        for key in ("held", "lost"):
            self.assertEqual(evaluate(fields[key + ".show"], {key: ""}), "none")
            self.assertEqual(evaluate(fields[key + ".show"], {key: "flag"}), "block")

    def test_mounted_damage_panels(self):
        page = status_damage.document()
        fields = {b["id"]: b["value"] for b in page["bindings"]}
        panels = page["root"]["children"]
        self.assertEqual([node["id"] for node in panels], ["pilot", "target"])
        for visible, display in ((True, "block"), (False, "none")):
            self.assertEqual(evaluate(fields["target.show"], {"targetVisible": visible}), display)
        # CG_DrawVehicleDamageHUD passes the actual shield ratio for the
        # pilot and replicated tenths for the target. Only hull pieces fade.
        for panel, left, recovery, shield, alpha in (("pilot", 5, 0, 333 / 700, 1), ("target", 535, .75, .4, .25)):
            with self.subTest(panel=panel):
                group = next(node for node in panels if node["id"] == panel)
                bounds = group["properties"]
                for prop, value, extent in (("left", left, 640), ("top", 378, 480),
                                            ("width", 100, 640), ("height", 100, 480)):
                    self.assertEqual(bounds[prop], ui.length(value * 100 / extent, "%"))
                parts = ("front", "back", "left", "right")
                layers = ["dmgIndicBackground", "dmgIndicFrame", "dmgIndicShield", *("icon_" + p for p in parts)]
                self.assertEqual([node["id"] for node in group["children"]], [panel + "-" + k for k in layers])
                state = {panel + ".recovery": recovery, panel + ".shields": shield, panel + ".alpha": alpha}
                for layer in layers:
                    name = panel + "-" + layer
                    # Switching target rigs must clear each optional material independently.
                    for image, display in (("q4-decl/jk3/" + layer, "block"), ("", "none")):
                        binding = {panel + ".veh_" + layer: image}
                        self.assertEqual(evaluate(fields[name + ".show"], binding), display)
                        self.assertEqual(evaluate(fields[name + ".graphic"], binding), image)
                for layer, rgba in (("dmgIndicBackground", [1, recovery, recovery, 1]),
                                    ("dmgIndicFrame", [1, 1, 1, 1]), ("dmgIndicShield", [0, .613, .097, shield])):
                    self.assertEqual([evaluate(x, state) for x in fields[panel + "-" + layer + ".tint"]], rgba)
                for part in parts:
                    for damage, rgb in enumerate(((0, 1, 0), (1, 1, 0), (1, 0, 0), (.25, .25, .25))):
                        state[panel + "." + part + "Damage"] = damage
                        tint = fields[panel + "-icon_" + part + ".tint"]
                        self.assertEqual([evaluate(x, state) for x in tint], [*rgb, alpha])

    def test_spectator_rows(self):
        fields = {b["id"]: b["value"] for b in status_duel.document()["bindings"]}
        for scale in (.5, 1, 1.3, 2):
            state = {"hud.scale": scale}
            versus = evaluate(fields["versusRow.top"], state) * 4.8
            join = evaluate(fields["join.top"], state) * 4.8
            self.assertAlmostEqual(join - versus, 20 * max(1, scale))
            self.assertAlmostEqual(join + 20 * max(1, scale), 460)
            self.assertGreaterEqual(versus, 380 - 1e-6)

    def test_duel_health(self):
        bindings = {b["id"]: b["value"] for b in status_duel.document()["bindings"]}
        for health, visible, length in ((-1, "none", 0), (0, "block", 0), (.5, "block", 31), (1.25, "block", 62)):
            state = {"leftHealth": health}
            self.assertEqual(evaluate(bindings["leftHealth.show"], state), visible)
            self.assertAlmostEqual(evaluate(bindings["leftHealthfill.width"], state), length * 100 / 640)
            self.assertAlmostEqual(evaluate(bindings["leftHealthempty.width"], state), (62 - length) * 100 / 640)

    def test_board_extra_local_row(self):
        bindings = {b["id"]: b["value"] for b in status_scores.document()["bindings"]}
        for count, display in ((19, "none"), (20, "block")):
            self.assertEqual(evaluate(bindings["row19_.show"], {"shown": count}), display)
        self.assertEqual(evaluate(bindings["headingName-label.text"], {"headingName": "Test"}), "Test")


class LoadTicks(unittest.TestCase):
    def test_retail_stages(self):
        for variant, top in (("jk2sp", 448), ("jk2mp", 448), ("jk3sp", 443), ("jk3mp", 448)):
            for scale in (1, 1.5):
                with self.subTest(variant=variant, scale=scale):
                    doc = ui.Document("test")
                    bar = loading_bar(doc, "meter", {"state": "progress"}, variant, scale=scale)
                    props = bar["properties"]
                    self.assertEqual([props[p]["value"] / scale for p in ("left", "top", "width", "height")],
                                     [112, top, 416, 32])
                    self.assertEqual(props["overflow"], ui.keyword("hidden"))
                    rail, left, fill, right = bar["children"]
                    for child in (rail, left, fill, right):
                        self.assertEqual(child["type"], "vector")
                        self.assertEqual(child["paths"][0]["blend"], "additive")
                    for child in (left, fill, right):
                        self.assertEqual(child["properties"]["top"], ui.length(12 * scale))
                        self.assertEqual(child["properties"]["height"], ui.length(8 * scale))
                    self.assertEqual(left["properties"]["left"], ui.length(20 * scale))
                    self.assertEqual(fill["properties"]["left"], ui.length(28 * scale))
                    for cap in (left, right):
                        self.assertEqual(cap["properties"]["width"], ui.length(8 * scale))
                    def edges(cap):
                        stops = cap["mask"]["paths"][0]["fill"]["stops"]
                        return [(stop["at"], stop["color"]["value"][3]) for stop in stops]
                    self.assertEqual(edges(left), [(1 - x, a) for x, a in reversed(edges(right))])
                    for stage in range(-1, 11):
                        state = {(b["node"], b["property"]): evaluate(b["value"], stage) for b in doc.bindings}
                        width = min(9, max(0, stage)) * 40
                        self.assertEqual(state["meter-fill", "width"], scale * width)
                        self.assertEqual(state["meter-fill", "display"], "block" if width else "none")
                        self.assertEqual(state["meter-end", "left"], scale * (28 + width))

    def test_setup_progress(self):
        import initialization

        page = initialization.document()
        fields = {b["id"]: b["value"] for b in page["bindings"]}
        state = {key: spec["initial"] for key, spec in page["state"].items()}
        self.assertEqual(evaluate(fields["progress.show"], state), "block")
        self.assertEqual(evaluate(fields["setup.show"], state), "none")
        state["setup.overall"] = .75
        self.assertEqual(evaluate(fields["progress.show"], state), "none")
        self.assertEqual(evaluate(fields["setup.show"], state), "block")
        self.assertEqual(evaluate(fields["overall.width"], state), 390)
        self.assertEqual(evaluate(fields["fraction.show"], state), "none")
        state["setup.fraction"] = .5
        self.assertEqual(evaluate(fields["fraction.show"], state), "block")
        self.assertEqual(evaluate(fields["fraction.width"], state), 260)

    def test_shipped_loading_sequence(self):
        import academy_loading
        import arena_loading
        import outcast_loading

        # Test the consumers too. The fill and the moving cap must use
        # the same completed stage, including when a second load starts.
        for variant, owner in (("jk2sp", outcast_loading), ("jk3sp", academy_loading),
                               ("jk2mp", arena_loading), ("jk3mp", arena_loading)):
            page = owner.document()
            fields = {b["id"]: b["value"] for b in page["bindings"]}
            state = {key: spec["initial"] for key, spec in page["state"].items()}
            self.assertEqual(state["map_loading"], 0)
            if variant.endswith("mp"):
                state["jk.academy"] = variant == "jk3mp"
                self.assertNotIn("continue.show", fields)
            samples = [(0, 0), *((i / 9, i) for i in range(1, 9)), (.999, 8), (1, 9), (0, 0)]
            for fraction, ticks in samples:
                with self.subTest(variant=variant, fraction=fraction):
                    state["map_loading"] = fraction
                    self.assertEqual(evaluate(fields["loading.width"], state), ticks * 60)
                    self.assertEqual(evaluate(fields["loading.end"], state), 42 + ticks * 60)
                    self.assertEqual(evaluate(fields["loading.show"], state), "block" if ticks else "none")
            state["map_loading"] = 1
            for fraction, width in ((0, 0), (.5, 240), (1, 540), (-1, 540)):
                state["jk.pbrFraction"] = fraction
                self.assertEqual(evaluate(fields["loading.width"], state), width)
                self.assertEqual(evaluate(fields["pbr-detail.show"], state), "none" if fraction < 0 else "block")
            if variant.endswith("sp"):
                for waiting in (False, True, False):
                    state["classic_continue"] = waiting
                    self.assertEqual(evaluate(fields["continue.show"], state), "block" if waiting else "none")
                    if variant == "jk3sp":
                        self.assertEqual(evaluate(fields["progress.show"], state), "none" if waiting else "block")

    def test_fraction_adapter(self):
        stage = loading_stage({"state": "progress"})
        for value, expected in ((-1, 0), (0, 0), (.11, 0), (1 / 9, 1), (.5, 4), (.999, 8), (1, 9), (2, 9)):
            self.assertEqual(evaluate(stage, value), expected)
        self.assertEqual(evaluate(tick_width(stage, 3, 5), 1), 15)
        with self.assertRaises(ValueError):
            tick_width(stage, 0, 5)


class ProjectedFeedback(unittest.TestCase):
    def bindings(self, page, **state):
        values = {key: spec["initial"] for key, spec in page["state"].items()}
        values.update(state)
        return {b["id"]: ([evaluate(entry, values) for entry in b["value"]]
                          if isinstance(b["value"], list) else evaluate(b["value"], values))
                for b in page["bindings"]}

    def test_projection_and_camera(self):
        def read(page, key, **state):
            return evaluate(next(b["value"] for b in page["bindings"] if b["id"] == key), state)

        for academy, title in ((False, "jk2"), (True, "jk3")):
            self.assertEqual(read(status_optics.document(), "window.art", academy=academy),
                             f"q4-decl/{title}/classic/zoomwindow")
        target = status_target.document()
        self.assertEqual(read(target, "reticle.show", reticle=""), "none")
        self.assertEqual(read(target, "reticle.left", x=320, width=32), 47.5)
        self.assertAlmostEqual(read(target, "reticle.top", y=240, height=48), 45)
        flash = status_view.flash()
        self.assertEqual(read(flash, "glow.left", x=320, size=40), 450)
        self.assertEqual(read(flash, "glow.show", clash=False), "none")
        camera = status_messages.document()
        for phase, display in (("bars", "block"), ("center", "none")):
            self.assertEqual(read(camera, "barBottom.show", phase=phase), display)

    def test_lock(self):
        for count in range(9):
            b = self.bindings(status_view.lock(), x=320, bottom=260, size=40, count=count,
                              pulse=.75, **{"hud.width": 1280})
            self.assertEqual(b["projection.scale"], [160, 0, 4/3, 1, 0])
            self.assertEqual(b["locked.show"], "block" if count == 8 else "none")
            self.assertEqual(b["locked.pulse"], .75)
            self.assertEqual(b["target.x"], 416)
            self.assertEqual(b["target.y"], 266)
            self.assertEqual(b["target.size"], [0, 0, 60/64, 60/64, 0])
            for i in range(8):
                self.assertEqual(b[f"ring{i}.show"], "block" if i < count else "none")

    def test_impact_and_tint(self):
        b = self.bindings(status_view.damage(), x=124, y=240, radiusX=40, radiusY=55)
        self.assertEqual([b["impact." + key] for key in ("left", "top", "width", "height")],
                         [126, 277.5, 120, 165])
        for red in (.2, .7):
            t = self.bindings(status_view.tint(), red=red, rage=.15, absorb=.1)
            grey = .2 if red < .7 else 0
            self.assertEqual(t["rage.tint"], [red, grey, grey, .15])
            self.assertEqual(t["absorb.tint"], [0, 0, .7, .05])
            self.assertEqual(t["protect.show"], "none")


class SelectorStrip(unittest.TestCase):
    def setUp(self):
        page = selector_document()
        self.bindings = {b["id"]: b["value"] for b in page["bindings"]}
        self.state = {key: spec["initial"] for key, spec in page["state"].items()}
        self.state["jk.label"] = "test"

    def value(self, key):
        return evaluate(self.bindings[key], self.state)

    def geometry(self, offset):
        return tuple(self.value(f"icon{offset + 3}.{key}") / 1.5 for key in ("left", "top", "width", "height"))

    def test_positions(self):
        self.assertEqual(self.geometry(0), (280, 400, 80, 80))
        self.assertEqual(self.geometry(-1), (228, 420, 40, 40))
        self.assertEqual(self.value("icon2.opacity"), .6)
        self.state["jk.force"] = True
        self.assertEqual(self.geometry(-1), (248, 425, 30, 30))
        self.assertEqual(self.geometry(0), (290, 410, 60, 60))
        self.assertEqual(self.geometry(1), (362, 425, 30, 30))
        self.assertEqual(self.value("icon2.opacity"), 1)
        self.state.update({"jk.force": False, "jk.arena": True})
        self.assertEqual(self.value("icon2.opacity"), 1)

    def test_inventory(self):
        self.state["jk.inventory"] = True
        self.assertEqual(self.geometry(-3), (112, 420, 40, 40))
        self.assertEqual(self.geometry(0), (280, 400, 80, 80))
        self.assertEqual(self.geometry(3), (488, 420, 40, 40))
        self.assertEqual(self.value("icon3-quantity.show"), "none")
        self.state["jk.count3"] = 0
        self.assertEqual(self.value("icon3-quantity.show"), "block")

    def test_labels(self):
        sp = self.value("normal-label.top")
        for academy in (True, False):
            for arena in (True, False):
                for inventory in (True, False):
                    self.state.update({"jk.academy": academy, "jk.arena": arena, "jk.inventory": inventory})
                    compact = academy and not arena and not inventory
                    self.assertEqual(self.value("small-label.show") == "block", compact)
                    self.assertEqual(self.value("normal-label.show") == "block", not compact)
                    self.assertEqual(self.value("normal-label.top"), sp - (1.5 if arena else 0))


if __name__ == "__main__":
    unittest.main()
