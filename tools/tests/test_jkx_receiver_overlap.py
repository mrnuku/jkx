# Copyright (C) 2026 JKX
"""Focused offline fixtures for JKX native receiver overlap."""

import tempfile
from pathlib import Path
import unittest
import zipfile

import receiver_overlap as overlap


ROOT = Path(__file__).resolve().parents[2]
PROC = b'''PROC "4"

model { /* name = */ "_area0" /* numSurfaces = */ 1 /* sky */ 0
/* surface 0 */ { "fixture/floor" /* numVerts = */ 3 /* numIndexes = */ 3
( 0 0 0 0 0 0 0 1 ) ( 1 0 0 1 0 0 0 1 ) ( 0 1 0 0 1 0 0 1 )
0 1 2
}
}
'''
MAP = b'''Version 2
{ "classname" "worldspawn" }
{ "classname" "light" "name" "primary" "light_radius" "4 6 8" }
{ "classname" "light" "name" "surface" "light_radius" "2 2 2" "surface_light" "1" "noshadows" "1" }
{ "classname" "light" "name" "off" "start_off" "1" }
{ "classname" "light" "name" "bake" "bake_only" "1" }
{ "classname" "light" "name" "sub" "light_group" "sub" }
'''


class ReceiverOverlapTest(unittest.TestCase):
    def test_roles_and_determinism(self):
        result = overlap.audit("fixture", MAP, PROC, 64)
        self.assertEqual(result, overlap.audit("fixture", MAP, PROC, 64))
        self.assertEqual(result["static_light_entities"], 5)
        self.assertEqual(result["sampled_light_volumes"], 4)
        self.assertEqual(result["all_authored_overlap"]["max"], 4)
        self.assertEqual(result["default_live_overlap"]["max"], 2)
        self.assertEqual(result["default_live_shadow_overlap"]["max"], 1)
        self.assertEqual(result["uncovered_live_receiver_percent"], 0)
        self.assertFalse(result["unresolved_lights"])

    def test_oriented_point_and_tilted_projector(self):
        point = overlap.Volume.from_fields({"light_radius": "10 20 30", "angle": "90", "light_center": "9 0 0"})
        self.assertTrue(point.contains((19, 9, 29)))
        self.assertFalse(point.contains((0, 11, 0)))
        projector = overlap.Volume.from_fields({
            "light_target": "0 0 100", "light_right": "50 0 0", "light_up": "0 50 0",
            "light_start": "0 0 20", "light_end": "60 0 100",
        })
        self.assertTrue(projector.contains((0, 0, 50)))
        self.assertFalse(projector.contains((0, 0, 19)))
        self.assertFalse(projector.contains((26, 0, 50)))
        self.assertTrue(projector.contains((-40, 0, 132)))
        self.assertFalse(projector.contains((40, 0, 132)))

    def test_reject_negative_indices(self):
        with self.assertRaisesRegex(ValueError, "index out of range"):
            overlap.audit("fixture", MAP, PROC.replace(b"0 1 2\n", b"-1 1 2\n"), 8)

    def test_pk4_higher_precedence_override(self):
        scratch = ROOT / ".tmp"
        scratch.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="jkx-overlap-test-", dir=scratch) as directory:
            directory = Path(directory)
            with zipfile.ZipFile(directory / "pak00.pk4", "w") as pack:
                pack.writestr("maps/test.map", b"obsolete")
                pack.writestr("maps/test.proc", PROC)
            with zipfile.ZipFile(directory / "pak01.pk4", "w") as pack:
                pack.writestr("maps/test.map", MAP)
            pair, sources = overlap.read_pk4_pair(directory, "maps/test")
            self.assertEqual(pair, [MAP, PROC])
            self.assertEqual([source["archive"] for source in sources], ["pak01.pk4", "pak00.pk4"])


if __name__ == "__main__":
    unittest.main()
