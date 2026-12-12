"""Exercise crawl publication without shipping or decoding retail music."""
from hashlib import sha256
import json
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
        self.enterContext(patch.object(music, "recipe", return_value={"source": sha256(b"mp3").hexdigest()}))

    def publish(self, title, source=b"mp3"):
        sample, binding = music.BINDINGS[title]
        shader = self.game / binding
        old = self.game / sample
        old.parent.mkdir(parents=True, exist_ok=True)
        old.write_bytes(b"pcm")
        shader.write_bytes(sample.encode())
        receipt = self.game / "movies.json" if title == "jk3" else None
        if receipt:
            receipt.write_text(json.dumps({sample: music.PCM, binding: sha256(shader.read_bytes()).hexdigest()}))
        if not music.share(self.game, title, source, receipt):
            self.assertTrue(old.exists())
            self.assertEqual(shader.read_text(), sample)
            return False
        self.assertFalse(old.exists())
        self.assertEqual(shader.read_text(), music.DESTINATION)
        self.assertEqual(self.target.read_bytes(), b"pcm")
        if receipt:
            self.assertEqual(json.loads(receipt.read_text()), {binding: sha256(shader.read_bytes()).hexdigest()})
        return music.share(self.game, title, source, receipt)

    def test_outcast_first(self):
        self.assertTrue(self.publish("jk2"))
        self.assertTrue(self.publish("jk3"))

    def test_academy_first(self):
        self.assertTrue(self.publish("jk3"))
        self.assertTrue(self.publish("jk2"))

    def test_modified_input(self):
        self.assertFalse(self.publish("jk2", b"modified"))
        self.assertFalse(self.target.exists())

    def test_conflict(self):
        self.assertTrue(self.publish("jk3"))
        self.target.write_bytes(b"edited")
        with self.assertRaises(FileExistsError):
            self.publish("jk2")
        self.assertEqual(self.target.read_bytes(), b"edited")


if __name__ == "__main__":
    unittest.main()
