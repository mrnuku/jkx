"""Verify the Pit2 entity recipe against the installed converted Pit."""
import sys
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from pit2_map import MAPS, generate, entities, ensure


class Pit2(unittest.TestCase):
    def setUp(self):
        self.text = (MAPS / "pit.map").read_text()

    def test_variant(self):
        result = generate(self.text)
        self.assertEqual(self.text.split('"player" "player_pit"')[1].split('\n}\n{\n"classname"')[0],
                         result.split('"player" "player_pit2"')[1].split('\n}\n{\n"classname"')[0])
        data = entities(result)
        self.assertEqual(data["worldspawn"]["player"], "player_pit2")
        self.assertEqual(data[data["q3_start_6"]["target2"]]["target"], "tavion")
        self.assertEqual(data[data["q3_start_6"]["target"]]["item2"], "shield_large")
        self.assertEqual(sum(v["classname"] == "light" for v in data.values()), 5)
        self.assertEqual(data["pit2_light_1"]["origin"], "672 -1088 624")
        with self.assertRaises((KeyError, ValueError)):
            generate(self.text.replace("q3_light_7", "q3_light_8"))

    def test_editor_changes_survive(self):
        with TemporaryDirectory(dir=ROOT / ".tmp") as temp:
            path = Path(temp) / "pit2.map"
            path.with_name("pit.map").write_text(self.text)
            ensure(path)
            changed = path.read_bytes().replace(b"672 -1088 624", b"672 -1088 625")
            path.write_bytes(changed)
            ensure(path)
            with self.assertRaises(ValueError):
                ensure(path, regenerate=True)
            self.assertEqual(path.read_bytes(), changed)


if __name__ == "__main__":
    unittest.main()
