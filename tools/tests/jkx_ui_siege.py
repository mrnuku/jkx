# Copyright (C) 2026 JKX
"""Verify the Academy class and objectives panels without a game install."""
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools/jkx/ui"), str(ROOT / "tools/ui")]
from jkx_controls import siege_document


class SiegeCompletion(unittest.TestCase):
    def test_completion_tiles(self):
        for objectives in (False, True):
            doc = siege_document(objectives=objectives)
            nodes = {node["id"]: node for node in doc["root"]["children"]}
            order = list(nodes)
            fields = {b["id"]: b["value"] for b in doc["bindings"]}
            self.assertNotIn("jk3/hud/cross", str(doc))
            for side, x in ((1, 22), (2, 273)):
                for n in range(1, 9):
                    with self.subTest(objectives=objectives, side=side, goal=n):
                        prefix = f"team{side}_obj{n}_"
                        key = prefix + "cross"
                        node = nodes[key]
                        self.assertEqual(node["type"], "vector")
                        self.assertGreater(order.index(key), order.index(prefix + "label-caption"))
                        self.assertEqual(fields[key + ".show"], {
                            "op": "select", "args": [{"state": prefix + "done"}, "block", "none"]})
                        props = node["properties"]
                        self.assertEqual(props["display"]["value"], "none")
                        rect = tuple(round(props[k]["value"] * scale) for k, scale in
                                     (("left", 6.4), ("top", 4.8), ("width", 6.4), ("height", 4.8)))
                        self.assertEqual(rect, (x, 120 + 30 * (n - 1), 24, 24))
                        shape, = node["paths"]
                        self.assertEqual(shape["fill"]["color"]["value"], [1, 1, 1, 1])
                        self.assertEqual(shape["commands"][-1]["op"], "close")
                        points = [(a["fraction"], b["fraction"]) for cmd in shape["commands"][:-1]
                                  for a, b in cmd["points"]]
                        # Two vertices at each beveled tip and four near the intersection.
                        for u in (0, 1):
                            for v in (0, 1):
                                self.assertEqual(sum(max(abs(a-u), abs(b-v)) < .125 for a, b in points), 2)
                        self.assertEqual(sum(max(abs(a-.5), abs(b-.5)) < .1 for a, b in points), 4)


if __name__ == "__main__":
    unittest.main()
