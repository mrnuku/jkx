# Copyright (C) 2026 JKX
"""Naming refresh checks: native LWO metadata, ownership and immutable inputs."""
from pathlib import Path
import os
import struct
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from refresh_content_names import Names, light_identity, numeric_identity, refresh, rewrite_lwo

NAMES = Names({"runtimeNames": {"jkx_luke": "luke"},
               "sourceSymbols": {"idJKXSaberDuelist": "jkxJedi"},
               "classes": {"idJKXSaberDuelist": {"new": "jkxJedi"}}})


def padded(value):
    value = value.encode() + b"\0"
    return value + b"\0" * (len(value) & 1)


def chunk(kind, value):
    return kind + struct.pack(">I", len(value)) + value + b"\0" * (len(value) & 1)


class ContentNamesTest(unittest.TestCase):
    def test_infix_names_keep_localization_identity(self):
        self.assertEqual("weapon_saber def_bolt", NAMES.text("weapon_jkx_saber def_jkx_bolt"))
        self.assertEqual("#str_jkx_saber", NAMES.text("#str_jkx_saber"))
        self.assertEqual("hungarian_jkx_captions.lang", NAMES.text("hungarian_jkx_captions.lang"))
        self.assertEqual("hungarian_jkx_classic.lang", NAMES.text("hungarian_jkx_classic.lang"))

    def test_lwo_surface_and_tags_keep_geometry(self):
        geometry = chunk(b"PNTS", struct.pack(">fff", 1.0, 2.0, 3.0))
        tail = b"COLR\x00\x0c" + struct.pack(">fff", 0.2, 0.3, 0.4)
        body = b"LWO2" + chunk(b"TAGS", padded("textures/jk2/jkx_luke")) + geometry
        body += chunk(b"SURF", padded("textures/jk2/jkx_luke") + padded("") + tail)
        source = b"FORM" + struct.pack(">I", len(body)) + body
        result = rewrite_lwo(source, NAMES)
        self.assertIn(geometry, result)
        self.assertIn(tail, result)
        self.assertNotIn(b"jkx_luke", result)
        self.assertEqual(result, rewrite_lwo(result, NAMES))
        self.assertEqual(len(result) - 8, struct.unpack(">I", result[4:8])[0])
        with self.assertRaises(ValueError):
            rewrite_lwo(source[:-1], NAMES)

    def test_refresh_breaks_cache_link_and_is_idempotent(self):
        with tempfile.TemporaryDirectory(dir=ROOT / ".tmp") as directory:
            base = Path(directory)
            root = base / "jkx"
            root.mkdir()
            cached = base / "cached.def"
            cached.write_text('entityDef jkx_luke { "spawnclass" "idJKXSaberDuelist" }')
            os.link(cached, root / "jkx_luke.def")
            (root / "test.lightgridpack").write_bytes(bytes(range(32)))
            before = cached.read_bytes()
            report = refresh(root, NAMES, apply=True)
            self.assertEqual(before, cached.read_bytes())
            self.assertFalse((root / "jkx_luke.def").exists())
            self.assertIn("jkxJedi", (root / "luke.def").read_text())
            self.assertEqual(bytes(range(32)), (root / "test.lightgridpack").read_bytes())
            self.assertEqual(1, len(report["unchangedGridPayloads"]))
            self.assertEqual([], refresh(root, NAMES, apply=False)["changes"])

    def test_collision_fails_before_writing(self):
        with tempfile.TemporaryDirectory(dir=ROOT / ".tmp") as directory:
            root = Path(directory) / "jkx"
            root.mkdir()
            for name in ("jkx_luke.def", "luke.def"):
                (root / name).write_text("unchanged")
            with self.assertRaises(ValueError):
                refresh(root, NAMES, apply=True)
            self.assertEqual("unchanged", (root / "jkx_luke.def").read_text())

    def test_numeric_and_light_values_survive_names(self):
        source = b'{ "classname" "light" "name" "jkx_luke" "light_radius" "64 128 300" "_color" "1 0.2 0.3" }'
        renamed = NAMES.text(source.decode()).encode()
        self.assertEqual(light_identity(source), light_identity(renamed))
        self.assertEqual(numeric_identity(source), numeric_identity(renamed))
        self.assertNotEqual(light_identity(source), light_identity(source.replace(b"300", b"301")))


if __name__ == "__main__":
    unittest.main()
