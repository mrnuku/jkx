# Copyright (C) 2026 JKX
"""Verify the disconnected Academy SP and MP palette before writing any UI files."""
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools/jkx/ui"), str(ROOT / "tools/ui")]
import build_retained_screens as ui
from panels import rect
from retained_jedi import _creation


def evaluate(expr, state):
    if not isinstance(expr, dict):
        return expr
    if "state" in expr:
        return state[expr["state"]]
    args = [evaluate(x, state) for x in expr["args"]]
    if expr["op"] == "==":
        return args[0] == args[1]
    if expr["op"] == "select":
        return args[1] if args[0] else args[2]
    raise ValueError(expr)


class JadenSwatches(unittest.TestCase):
    def test_palette(self):
        shader = "q4-decl/jk3/hud/player/gfx/menus/players/jedi_hf/tintchoice_hf_red1"
        for arena in (False, True):
            doc = ui.Document("palette")
            doc.events = {key: [] for key in ("jkHide", "jk-back", "play.multiplayerSetup", "onDeactivate")}
            creation, _ = _creation(doc, rect, lambda name, path, box, show: ui.picture(name, path, box),
                                    lambda *args: [], arena=arena)
            nodes = {node["id"]: node for node in ui.walk_nodes(creation)}
            values = {binding["id"]: binding["value"] for binding in doc.bindings}
            for i in range(9):
                key = f"jaden-tint{i}"
                fill = nodes[key + "-white"]["properties"]
                self.assertEqual(fill["background-color"], ui.colour([1, 1, 1, 1]))
                for axis, value in rect(1, 1, 30, 30).items():
                    self.assertEqual(fill[axis], value)
                self.assertEqual(doc.events[key][0]["values"]["jk.option"], i)
                self.assertEqual(doc.events[key][1]["action"], "multiplayerPanel" if arena else "campaignNew")
                for icon in ("q4-decl/_white", shader, ""):
                    state = {f"jk.swatch{i}": icon, "jk.chosen3": i}
                    self.assertEqual(evaluate(values[key + ".visible"], state), "block" if icon else "none")
                    self.assertEqual(evaluate(values[key + ".fill"], state), "block" if icon == "q4-decl/_white" else "none")
                    self.assertEqual(evaluate(values[key + ".material"], state), "none" if icon == "q4-decl/_white" else "block")
                    self.assertEqual(evaluate(values[key + ".image"], state), shader if icon == shader else "")
                    self.assertEqual(evaluate(values[key + ".mark"], state), "block")
                    state["jk.chosen3"] = (i + 1) % 9
                    self.assertEqual(evaluate(values[key + ".mark"], state), "none")


if __name__ == "__main__":
    unittest.main()
