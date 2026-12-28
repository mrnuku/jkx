# Copyright (C) 2026 JKX
"""Check JKX editor previews independently of a running NetRadiant instance."""

from pathlib import Path
import sys
import tempfile
import unittest
import xml.etree.ElementTree as ET

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "jkx"))
from netradiant import FLARE, ROOT, SURFACE, VOLUME, editor_flare, editor_surface, editor_volume, write_game_profile


class GameProfileTest(unittest.TestCase):
    def test_create_and_refresh(self):
        scratch = ROOT / ".tmp"
        scratch.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=scratch) as work:
            packs = Path(work)
            games = packs / "games"
            games.mkdir()
            source = games / "q4.game"
            source.write_text('<game name="Quake 4"/>', encoding="utf-8")
            write_game_profile(packs)
            target = games / "jkx.game"
            self.assertEqual(ET.parse(target).getroot().get("engine_win32"), "jkx.exe")
            target.write_text('<game custom="keep" engine_win32="old.exe"/>', encoding="utf-8")
            write_game_profile(packs, refresh=True)
            entry = ET.parse(target).getroot()
            self.assertEqual(entry.get("custom"), "keep")
            self.assertEqual(entry.get("engine_win32"), "jkx.exe")
            self.assertEqual(ET.parse(source).getroot().get("name"), "Quake 4")


class MaterialTest(unittest.TestCase):
    def preview(self, body):
        source = b"textures/jk2/example_m1/material\n{\n" + body + b"\n}\n"
        result = SURFACE.sub(editor_surface, source)
        self.assertEqual(SURFACE.sub(editor_surface, result), result)
        return result

    def test_glass_field_water(self):
        for flags, opacity in [(b"bounce\ntexgen reflect", b"0.35"), (b"bounce", b"0.5"),
                               (b"water", b"0.5"), (b"twoSided", b"0.65")]:
            result = self.preview(b'translucent\n' + flags + b'\n{\nblend add\nmap "textures/a.jpg"\n}')
            self.assertIn(b'qer_editorimage "textures/a.jpg"', result)
            self.assertTrue(result.endswith(b"qer_trans " + opacity + b"\n}\n"))

    def test_opaque(self):
        for stage in (b'blend gl_one, gl_zero\nmap "textures/a.jpg"',
                      b'blend diffusemap\nmap invertAlpha( "textures/a.jpg" )',
                      b'cameraCubeMap "textures/cube"', b'videoMap loop "video/intro.roq"'):
            result = self.preview(b"{\n" + stage + b"\n}")
            self.assertIn(b"qer_editorimage", result)
            self.assertNotIn(b"qer_trans", result)
        self.assertNotIn(b"qer_editorimage", self.preview(b'{\nblend diffusemap\nmap "textures/a.jpg"\n}'))

    def test_collision_and_flare(self):
        source = b"textures/jk2/example/collision/opaque/surface_8\n{\nforceOpaque\n}\n"
        self.assertIn(b"qer_trans 0.12", VOLUME.sub(editor_volume, source))
        source = b"lights/jk2/example/fixture_flare_half\n{\ndeform flare 8\n{\nmap _quadratic\n}\n}\n"
        self.assertIn(b"qer_editorimage gfx/guis/white.tga", FLARE.sub(editor_flare, source))


if __name__ == "__main__":
    unittest.main()
