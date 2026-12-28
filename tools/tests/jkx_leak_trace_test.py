# Copyright (C) 2026 JKX
"""Analytic cases for the read-only dmap pointfile inspector."""
from io import StringIO
import math
from pathlib import Path
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parent))
import jkx_leak_trace as leak


def box(source, xmin, xmax, ymin=-1, ymax=1):
    # Non-unit authored planes test distance and offset normalization.
    planes = [(-2, 0, 0, 2*xmin), (3, 0, 0, -3*xmax),
              (0, -1, 0, ymin), (0, 1, 0, -ymax), (0, 0, -1, -1), (0, 0, 1, -1)]
    body = "".join(f'( {x} {y} {z} {d} ) ( ( 1 0 0 ) ( 0 1 0 ) ) "test"\n' for x, y, z, d in planes)
    return f"// source brush {source}\n{{\nbrushDef3\n{{\n{body}}}\n}}\n"


def inspect(points, *brushes, radius=16):
    world = 'Version 3\n{\n"classname" "worldspawn"\n{\npatchDef3\n{\n}\n}\n'
    document = world + "".join(brushes) + "}\n{\n" + box(99, -10, 10) + "}\n"
    with patch.object(Path, "open", return_value=StringIO(document)):
        return leak.summary(Path("sample.map"), points, radius)


class LeakTraceTest(unittest.TestCase):
    def test_crosses_multiple_brushes_in_path_order(self):
        report = inspect([(-3, 0, 0), (3, 0, 0)], box(8, 1, 2), box(4, -2, -1), radius=0)
        self.assertEqual((report["brushes"], report["crossed"]), (2, 2))
        first, second = report["crossings"]
        self.assertEqual((first["primitive"], first["source"]), (2, "source brush 4"))
        self.assertEqual(second["primitive"], 1)
        self.assertEqual(first["entry"]["face"]["plane"], (-1, 0, 0, -2))
        self.assertEqual(first["exit"]["face"]["plane"], (1, 0, 0, 1))
        self.assertEqual(first["entry"]["point"], (-2, 0, 0))
        self.assertEqual(first["exit"]["point"], (-1, 0, 0))
        self.assertIsNone(report["gap"])

    def test_bent_path_reentry_and_repeated_point(self):
        report = inspect([(-2, 0, 0), (0, 0, 0), (0, 0, 0), (0, 2, 0), (0, 0, 0)], box(7, -1, 1))
        self.assertEqual(report["crossed"], 1)
        first, second = report["crossings"]
        self.assertEqual(first["length"], 2)
        self.assertEqual(first["entry"]["face"]["side"], 0)
        self.assertEqual(first["exit"]["face"]["side"], 3)
        self.assertEqual(first["exit"]["segment"], 2)
        self.assertIsNone(second["exit"]["face"])

    def test_inside_endpoints(self):
        hit, = inspect([(0, 0, 0), (0.5, 0.5, 0)], box(1, -1, 1))["crossings"]
        self.assertIsNone(hit["entry"]["face"])
        self.assertIsNone(hit["exit"]["face"])
        self.assertAlmostEqual(hit["length"], math.sqrt(0.5))

    def test_grazing_and_stationary_segments(self):
        for points in [[(-2, 1, 0), (2, 1, 0)], [(0, 2, 0), (2, 0, 0)],
                       [(0, 0, 0), (0, 0, 0)], [(-2, 0.9999999, 0), (2, 0.9999999, 0)]]:
            with self.subTest(points=points):
                self.assertEqual(inspect(points, box(1, -1, 1))["crossed"], 0)

    def test_gap_requires_overlapping_bounded_faces(self):
        points = [(0, -3, 0), (0, 3, 0)]
        left = box(1, -2, -0.5)
        right = box(2, 0.25, 2)
        gap = inspect(points, left, right)["gap"]
        self.assertEqual(gap["width"], 0.75)
        self.assertEqual(gap["point"], (0, 0, 0))
        self.assertEqual({f["side"] for f in gap["faces"]}, {0, 1})
        self.assertIsNone(inspect(points, left, right, radius=0.4)["gap"])
        self.assertIsNone(inspect(points, left, box(2, 0.25, 2, 1.5, 2))["gap"])


if __name__ == "__main__":
    unittest.main()
