"""Exercise crawl publication without shipping or decoding retail music."""
from hashlib import sha256
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
import shared_music as music


class Publication(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(dir=ROOT / ".tmp")
        self.addCleanup(temporary.cleanup)
        self.game = Path(temporary.name)
        self.target = self.game / music.DESTINATION
        self.enterContext(patch.object(music, "PCM", sha256(b"pcm").hexdigest()))
        self.sample = self.game / "sample.wav"
        self.target.parent.mkdir(parents=True)

    def test_both_install_orders(self):
        self.sample.write_bytes(b"pcm")
        music.validate_shared(self.sample, self.target)
        self.target.write_bytes(b"pcm")
        music.validate_shared(self.sample, self.target)
        self.sample.unlink()
        music.validate_shared(self.sample, self.target)

    def test_conflict(self):
        self.sample.write_bytes(b"pcm")
        self.target.write_bytes(b"edited")
        with self.assertRaises(FileExistsError):
            music.validate_shared(self.sample, self.target)
        self.assertEqual(self.target.read_bytes(), b"edited")

    def test_invalid_export(self):
        self.sample.write_bytes(b"modified")
        with self.assertRaises(FileExistsError):
            music.validate_shared(self.sample, self.target)

    def test_missing(self):
        with self.assertRaises(FileNotFoundError):
            music.validate_shared(self.sample, self.target)


if __name__ == "__main__":
    unittest.main()
