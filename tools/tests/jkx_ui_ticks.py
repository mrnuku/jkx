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
from jkx_controls import siege_document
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
from status_selector import document as selector_document
from ticks import loading_bar, loading_stage, tick_width


def evaluate(expr, value):
    if not isinstance(expr, dict):
        return expr
    if expr == {"state": "progress"}:
        return value
    if "state" in expr:
        return value[expr["state"]]
    ops = {"==": operator.eq, "/": operator.truediv, "<": operator.lt, "!": operator.not_, "&&": operator.and_, "!=": operator.ne, ">=": operator.ge,
           "-": operator.sub, "+": operator.add, "*": operator.mul, ">": operator.gt, "floor": math.floor,
           "select": lambda test, a, b: a if test else b, "clamp": lambda v, lo, hi: min(hi, max(lo, v))}
    return ops[expr["op"]](*(evaluate(arg, value) for arg in expr["args"]))


class MatchPanels(unittest.TestCase):
    def test_localized_cell_sizes(self):
        # A long status fits its own cell without shrinking the next score.
        fields = {b["id"]: b["value"] for b in status_scores.document()["bindings"]}
        state = {"row0_scoreSize": 10, "row1_scoreSize": 18}
        for layer in ("shadow", "label"):
            for prop in ("font-size", "line-height"):
                self.assertEqual(evaluate(fields[f"row0_score-{layer}.{prop}"], state), 15)
                self.assertEqual(evaluate(fields[f"row1_score-{layer}.{prop}"], state), 27)
        for options, key in (({}, "class0"), ({"objectives": True}, "objectives"),
                             ({"briefing": True}, "caption0")):
            page = siege_document(**options)
            fields = {b["id"]: b["value"] for b in page["bindings"]}
            for layer in ("caption", "shadow"):
                self.assertEqual(evaluate(fields[f"{key}-{layer}.size"], {key + "Size": 12}), 18)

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

    def test_flag_and_damage_layers(self):
        fields = {b["id"]: b["value"] for b in status_team.document()["bindings"]}
        for key in ("held", "lost"):
            self.assertEqual(evaluate(fields[key + ".show"], {key: ""}), "none")
            self.assertEqual(evaluate(fields[key + ".show"], {key: "flag"}), "block")
        fields = {b["id"]: b["value"] for b in status_damage.document()["bindings"]}
        for damage, rgb in enumerate(((0, 1, 0), (1, 1, 0), (1, 0, 0), (.25, .25, .25))):
            state = {"target.frontDamage": damage, "target.alpha": .6}
            self.assertEqual([evaluate(x, state) for x in fields["target-icon_front.tint"]], [*rgb, .6])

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
