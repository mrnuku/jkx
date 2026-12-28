"""Run directly to check dependency review isolation without a running service."""
import json
from pathlib import Path
import sys
import tempfile
import unittest
from zipfile import ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "jkx"))
import sourcemap_blockers as blockers


class HeldTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.path = self.root / "Trigger.cpp"
        self.path.write_text("UseTriggerJK3MP();\n", encoding="utf8")
        self.dep = "dispatch:Trigger.cpp#UseTriggerJK3MP"
        self.row = dict(id="presentation.hack-progress", variants={
            "jk3mp": dict(status=dict(rule="blocked", extra="blocked"), source=["CG_DrawHaqrBar"]),
            "jk2mp": dict(status=dict(rule="inactive"))})
        for v, record in self.row["variants"].items():
            for o in record["status"]:
                self.record(v, o, [self.dep if v == "jk3mp" else "source:Trigger.cpp#Unused"])

    def inventory(self):
        return blockers.Inventory(self.root, {"jk3": self.root})

    def record(self, variant, outcome, dependencies):
        blockers.review(self.row, variant, outcome, self.inventory(), dependencies=dependencies,
                        check="replicated clocks", owner="HUD", evidence="trace", revision="test")

    def scan(self):
        return blockers.scan([json.loads(json.dumps(self.row))], self.inventory())

    def test_change_and_renew(self):
        blockers.require_current(self.scan())
        self.path.write_text("UseTriggerJK3MP( duration );", encoding="utf8")
        result = self.scan()
        self.assertEqual(len(result["pending"]), 2)
        self.assertEqual(result["reverse"][self.dep], list(result["pending"]))
        self.assertEqual(result, self.scan())
        with self.assertRaises(ValueError):
            blockers.require_current(result)
        self.record("jk3mp", "rule", [self.dep])
        self.assertEqual(list(self.scan()["pending"]), ["presentation.hack-progress/jk3mp/extra"])
        self.assertEqual(self.row["variants"]["jk3mp"]["status"]["rule"], "blocked")

    def test_missing(self):
        self.row["variants"]["jk3mp"].pop("source")
        self.assertEqual(len(self.scan()["pending"]), 2)
        self.path.unlink()
        self.assertEqual(len(self.scan()["pending"]), 3)

    def test_new_media(self):
        with ZipFile(self.root / "assets0.pk3", "w") as pack:
            pack.writestr("other", b"x")
        self.record("jk3mp", "rule", ["jk3:gfx/target.tga"])
        blockers.require_current(self.scan())
        with ZipFile(self.root / "assets1.pk3", "w") as pack:
            pack.writestr("GFX/Target.tga", b"x")
        self.assertEqual(list(self.scan()["pending"]), ["presentation.hack-progress/jk3mp/rule"])

    def test_unreviewed(self):
        self.row["variants"]["jk2mp"].pop("dependencyReviews")
        self.assertEqual(list(self.scan()["pending"]), ["presentation.hack-progress/jk2mp/rule"])


if __name__ == "__main__":
    unittest.main()
