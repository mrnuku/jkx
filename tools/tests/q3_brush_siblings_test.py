# Copyright (C) 2026 JKX
"""Coverage gates for dmap-verified Q3 brush siblings."""
from pathlib import Path
import struct
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from q3_brush_siblings import _bounds, _covered, qualify


def triangle(points, shift=0, z=0, normal=1):
    return [(x, y, z, x + shift, y, 0, 0, normal) for x, y in points]


class BrushSiblingCoverage(unittest.TestCase):
    source = triangle([(0, 0), (2, 0), (0, 2)])

    def covers(self, *triangles, repeating=False):
        return _covered(self.source, [(_bounds(t), t) for t in triangles], repeating)

    def test_retriangulated_face(self):
        left = triangle([(0, 0), (1, 1), (0, 2)])
        right = triangle([(0, 0), (2, 0), (1, 1)])
        self.assertTrue(self.covers(left, right))
        self.assertFalse(self.covers(left, left))

    def test_interior_hole(self):
        corners = [
            triangle([(0, 0), (1, 0), (0, 1)]),
            triangle([(1, 0), (2, 0), (1, 1)]),
            triangle([(0, 1), (1, 1), (0, 2)]),
        ]
        self.assertFalse(self.covers(*corners))

    def test_uv_shift_and_scale(self):
        points = [(0, 0), (2, 0), (0, 2)]
        self.assertFalse(self.covers(triangle(points, shift=3)))
        self.assertTrue(self.covers(triangle(points, shift=3), repeating=True))
        self.assertFalse(self.covers(triangle(points, shift=0.1), repeating=True))
        scaled = triangle(points)
        scaled[1] = (2, 0, 0, 4, 0, 0, 0, 1)
        self.assertFalse(self.covers(scaled, repeating=True))

    def test_wrong_plane_or_facing(self):
        points = [(0, 0), (2, 0), (0, 2)]
        self.assertFalse(self.covers(triangle(points, z=1)))
        self.assertFalse(self.covers(triangle(points, normal=-1)))


class ReportOnly(unittest.TestCase):
    def test_empty_report_leaves_map_byte_identical(self):
        with tempfile.TemporaryDirectory() as tmp:
            game = Path(tmp)
            mapped = game / "maps/jk2/test.map"
            mapped.parent.mkdir(parents=True)
            original = b'Version 3\n{\n"classname" "worldspawn"\n"q3_brush_world" "1"\n}\n'
            mapped.write_bytes(original)
            table = game / "reports/jk2/test.surfaces.tsv"
            table.parent.mkdir(parents=True)
            table.write_text("surface\ttype\tmaterial\ttriangles\tbrush\tside\twave\tuv\tstatus\n", encoding="utf-8")
            bsp = game / "test.bsp"
            bsp.write_bytes(b"RBSP" + struct.pack("<I", 1) + bytes(18 * 8))
            qualify(mapped, lambda _: self.fail("unexpected compile"), bsp)
            self.assertEqual(mapped.read_bytes(), original)
            self.assertEqual(table.with_name("test.coverage.tsv").read_text(), table.read_text())
            self.assertFalse(table.with_name("test.unhandled.lwo").exists())

    def test_runtime_residual_reference_rejected(self):
        with tempfile.TemporaryDirectory() as tmp:
            mapped = Path(tmp) / "test.map"
            mapped.write_text('"q3_brush_world" "1"\n"name" "q3_source_world"\n')
            with self.assertRaisesRegex(ValueError, "depends on the residual"):
                qualify(mapped, lambda _: self.fail(), Path(tmp) / "unused.bsp")


if __name__ == "__main__":
    unittest.main()
