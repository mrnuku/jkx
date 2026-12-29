# Copyright (C) 2026 JKX
"""Compare retained panels to Raven Window_Paint and CG_DrawClientScore."""
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools/jkx/ui"), str(ROOT / "tools/ui")]

import build_retained_screens as ui
from panels import artwork, panel


def corners(path):
    return [step["points"][0] for step in path["commands"] if step["op"] != "close"]


class Panels(unittest.TestCase):
    def test_local_score(self):
        # Both MP cg_scoreboard.c files use SB_SCORELINE_X 100, a five
        # unit overhang, a two unit row offset and 70% of the current fade.
        for large in (True, False):
            height = 25 if large else 15
            node = panel("local", (95, 102, 450, height), ui.solid([0, 0, .7, .7 * .5]))
            self.assertEqual(node["properties"]["left"], ui.length(142.5))
            self.assertEqual(node["properties"]["top"], ui.length(153))
            paint, = node["children"]
            self.assertEqual(paint["properties"]["pointer-events"], ui.keyword("none"))
            fill, = paint["paths"]
            bottom = 37.5 if large else 22.5
            self.assertEqual(corners(fill), [[0, 0], [675, 0], [675, bottom], [0, bottom]])
            self.assertEqual(fill["fill"]["color"]["value"], [0, 0, .7, .35])

    def test_window_paint(self):
        art = artwork("portrait", "textures/jk3/test", (-5, 0, 60, 30))
        node = panel("window", (0, 0, 40, 20), ui.solid([0, 0, 0, .5]), border=(1, 1, 1, 1),
                     size=2, children=[art], clip=True)
        self.assertEqual(node["properties"]["overflow"], ui.keyword("hidden"))
        self.assertIs(node["children"][-1], art)
        fill, *edges = node["children"][0]["paths"]
        self.assertEqual(corners(fill), [[3, 3], [58.5, 3], [58.5, 28.5], [3, 28.5]])
        self.assertEqual([edge["id"] for edge in edges], ["top", "bottom", "left", "right"])
        for axis, pair in [("horizontal", edges[:2]), ("vertical", edges[2:])]:
            frame = panel("edge", (0, 0, 40, 20), None, border=(1, 1, 1, 1), sides=axis, size=2)
            self.assertEqual(frame["children"][0]["paths"], pair)

    def test_atlas(self):
        # VectorElement::RenderImage calculates both edges from centre and scale.
        props = artwork("slot", "atlas", (0, 0, 10, 10), (.25, .5, .5, 1))["properties"]
        for axis, expected in [("x", (.25, .5)), ("y", (.5, 1))]:
            centre = .5 + props["image-offset-" + axis]["value"]
            half = props["image-scale-" + axis]["value"] / 2
            self.assertEqual((centre - half, centre + half), expected)
        with self.assertRaises(ValueError):
            artwork("slot", "atlas", (0, 0, 10, 10), (0, 0, 0, 1))


if __name__ == "__main__":
    unittest.main()
