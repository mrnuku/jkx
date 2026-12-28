# Copyright (C) 2026 JKX
"""Verify the Pit2 entity recipe against the installed converted Pit."""
import re
import sys
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from pit2_map import MAPS, derive, ensure
from loose_map import digest, guard, publish

HEADER = re.compile(r'(?m)^\{\n((?:"[^"\n]+" "[^"\n]*"\n)+)')
PAIR = re.compile(r'^"([^"]+)" "([^"]*)"$', re.M)


def entities(text):
    result = {}
    for match in HEADER.finditer(text):
        pairs = PAIR.findall(match[1])
        fields = dict(pairs)
        key = fields.get("name", fields["classname"])
        if key in result or len(fields) != len(pairs):
            raise ValueError(f"Ambiguous Pit entity {key}")
        result[key] = fields
    return result


class LooseMap(unittest.TestCase):
    def setUp(self):
        tmp = TemporaryDirectory(dir=ROOT / ".tmp")
        self.addCleanup(tmp.cleanup)
        self.source = Path(tmp.name) / "pending.map"
        self.path = self.source.with_name("working.map")
        self.review = self.path.with_suffix(".regenerated.map")
        self.receipt = self.path.with_suffix(".map.sha256")
        self.source.write_bytes(b"first")

    def test_receipt_and_refresh(self):
        self.assertTrue(publish(self.source, self.path))
        self.assertEqual(self.receipt.read_text().strip(), digest(self.path))
        original = self.path.stat().st_mtime_ns
        self.assertTrue(publish(self.source, self.path))
        self.assertEqual(self.path.stat().st_mtime_ns, original)
        self.source.write_bytes(b"second")
        self.assertTrue(publish(self.source, self.path))
        self.assertEqual(self.path.read_bytes(), b"second")
        self.assertEqual(self.receipt.read_text().strip(), digest(self.path))
        self.assertFalse(self.review.exists())

    def test_missing_receipt_and_edited_candidate(self):
        self.path.write_bytes(b"manual")
        self.assertFalse(publish(self.source, self.path))
        self.assertFalse(self.receipt.exists())
        self.assertEqual(self.review.read_bytes(), b"first")
        self.review.write_bytes(b"manual review")
        self.assertFalse(publish(self.source, self.path))
        self.assertEqual(self.path.read_bytes(), b"manual")
        self.assertEqual(self.review.read_bytes(), b"manual review")
        self.assertEqual(len(list(self.path.parent.glob("working.regenerated-*.map"))), 1)

    def test_transaction_guard(self):
        self.path.write_bytes(b"original")
        previous = digest(self.path)
        guard(self.source, self.path, previous)
        self.path.write_bytes(b"edited")
        with self.assertRaises(FileExistsError):
            guard(self.source, self.path, previous)
        self.assertEqual(self.path.read_bytes(), b"edited")
        self.assertEqual(self.review.read_bytes(), b"first")


class Pit2(unittest.TestCase):
    def setUp(self):
        self.text = (MAPS / "pit.map").read_text()

    def test_variant(self):
        with derive(MAPS / "pit.map") as generated:
            result = generated.read_text(encoding="utf-8")
        self.assertEqual(self.text.split('"player" "player_kyle"')[1].split('\n}\n{\n"classname"')[0],
                         result.split('"player" "player_pit2"')[1].split('\n}\n{\n"classname"')[0])
        data = entities(result)
        self.assertEqual(data["worldspawn"]["player"], "player_pit2")
        self.assertEqual(data[data["q3_start_6"]["target2"]]["target"], "tavion")
        self.assertEqual(data[data["q3_start_6"]["target"]]["item2"], "shield_large")
        self.assertEqual(sum(v["classname"] == "light" for v in data.values()), 5)
        self.assertEqual(data["pit2_light_1"]["origin"], "672 -1088 624")
        with TemporaryDirectory(dir=ROOT / ".tmp") as temp:
            path = Path(temp) / "pit.map"
            path.write_text(self.text.replace("q3_light_7", "q3_light_8"))
            with self.assertRaisesRegex(ValueError, "ambiguous entity"):
                with derive(path):
                    self.fail("Ambiguous light was accepted")

    def test_editor_changes_survive(self):
        with TemporaryDirectory(dir=ROOT / ".tmp") as temp:
            path = Path(temp) / "pit2.map"
            path.with_name("pit.map").write_text(self.text)
            ensure(path)
            changed = path.read_bytes().replace(b"672 -1088 624", b"672 -1088 625")
            path.write_bytes(changed)
            ensure(path)
            with self.assertRaises(FileExistsError):
                ensure(path, regenerate=True)
            self.assertEqual(path.read_bytes(), changed)
            self.assertTrue(path.with_suffix(".regenerated.map").is_file())


if __name__ == "__main__":
    unittest.main()
