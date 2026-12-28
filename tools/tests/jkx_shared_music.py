# Copyright (C) 2026 JKX
"""Exercise crawl publication without shipping or decoding retail music."""
from hashlib import sha256
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import Mock, patch
import wave

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
import convert_yavin as yavin
import shared_music as music


def native_files(game, title):
    key = music.crawl_sample(title)
    sample = game / key
    sample.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(sample), "wb") as audio:
        audio.setparams((1, 2, 22050, 0, "NONE", "not compressed"))
        audio.writeframes(b"\x01\x00" * (32 if title == "jk2" else 64))
    shader = "sound/jk2_crawl.sndshd" if title == "jk2" else "sound/jk3_opening.sndshd"
    (game / shader).write_text(f"{title}/crawl_music\n{{\nglobal\n{key}\n}}\n", encoding="ascii")
    return [key, shader]


class Publication(unittest.TestCase):
    def setUp(self):
        (ROOT / ".tmp").mkdir(exist_ok=True)
        temporary = tempfile.TemporaryDirectory(dir=ROOT / ".tmp")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name).resolve()
        self.game = self.root / "installed/jkx"
        self.scratch = self.root / "scratch/jkx"
        self.receipt = self.root / ".tmp/jkx/jk3-movies.json"
        self.receipt.parent.mkdir(parents=True)
        for key, path in (("ROOT", self.root), ("RUNTIME", self.game.parent), ("PROFILE", self.scratch.parent)):
            self.enterContext(patch.object(yavin, key, path))
        self.run = Mock()

    def previous(self):
        keys = [f"video/jk3/{name}.roq" for name in ("jk0101_sw", "ja01", "ja02", "ja03")]
        for key in keys:
            (self.game / key).parent.mkdir(parents=True, exist_ok=True)
            (self.game / key).write_bytes(key.encode())
        old = self.game / "sound/jkx/music/cinematic_1.wav"
        old.parent.mkdir(parents=True)
        old.write_bytes(b"old shared sample")
        keys.append("sound/jk3_opening.sndshd")
        (self.game / keys[-1]).write_text("sound/jkx/music/cinematic_1.wav")
        receipt = {key: sha256((self.game / key).read_bytes()).hexdigest() for key in keys}
        self.receipt.write_text(json.dumps(receipt))
        return old

    def test_title_bindings(self):
        for title in ("jk3", "jk2"):
            native_files(self.game, title)
        for title in ("jk2", "jk3"):
            music.validate_crawl(self.game, title)
        shader = self.game / "sound/jk3_opening.sndshd"
        shader.write_text(shader.read_text().replace("sound/jk3", "sound/jk2"))
        with self.assertRaises(ValueError):
            music.validate_crawl(self.game, "jk3")
        sample = self.game / music.crawl_sample("jk2")
        sample.write_bytes(sample.read_bytes()[:-2])
        with self.assertRaises(ValueError):
            music.validate_crawl(self.game, "jk2")

    def test_receipt_upgrade(self):
        old = self.previous()
        keys = native_files(self.scratch, "jk3")
        with patch.object(yavin, "campaign_assets", return_value=keys) as export:
            yavin.publish_movies(self.root, self.run)
            music.validate_crawl(self.game, "jk3")
            scripts = self.game / "maps/jk3"
            scripts.mkdir(parents=True, exist_ok=True)
            (scripts / "new_scene.script").write_text("sys.jkxVideoPlay( \"jk3_ja05\" );")
            yavin.publish_movies(self.root, self.run)
            export.assert_called_once_with(self.root, self.run, "movies")
            self.run.assert_not_called()
        receipt = json.loads(self.receipt.read_text())
        self.assertEqual(len(receipt), 6)
        self.assertEqual(old.read_bytes(), b"old shared sample")
        sample = self.game / keys[0]
        self.assertEqual(receipt[keys[0]], sha256(sample.read_bytes()).hexdigest())
        sample.write_bytes(b"edited")
        with self.assertRaises(FileExistsError):
            yavin.publish_movies(self.root, self.run)

    def test_missing_and_unowned(self):
        self.previous()
        keys = native_files(self.scratch, "jk3")
        with patch.object(yavin, "campaign_assets", return_value=keys[1:]):
            with self.assertRaises(ValueError):
                yavin.publish_movies(self.root, self.run)
        dest = self.game / keys[0]
        dest.parent.mkdir(parents=True)
        dest.write_bytes((self.scratch / keys[0]).read_bytes())
        with self.assertRaises(FileExistsError):
            yavin.publish_movies(self.root, self.run)

    def test_receipt_failure_restores_old_outputs(self):
        self.previous()
        keys = native_files(self.scratch, "jk3")
        shader = self.game / keys[1]
        old = shader.read_bytes()
        self.receipt.with_suffix(".pending").mkdir()
        with patch.object(yavin, "campaign_assets", return_value=keys):
            with self.assertRaises(OSError):
                yavin.publish_movies(self.root, self.run)
        self.assertEqual(shader.read_bytes(), old)
        self.assertFalse((self.game / keys[0]).exists())


if __name__ == "__main__":
    unittest.main()
