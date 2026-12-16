"""Run with the same tree-sitter environment as gameplay_inventory.py."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "jkx"))
import source_map as sm


def definitions(source, path="game/example.cpp"):
    return sm.parse(path, source.encode())


class SourceMapTest(unittest.TestCase):
    def test_mvsdk_overlay_preserves_raven_and_flags_version_decisions(self):
        release = definitions("int step(){return 1;} void old(){}")
        sdk = definitions("int step(){return jk2gameplay == VERSION_1_04;} void added(){}")
        before = release[0]["fp"].copy()
        extras = sm.compare_mvsdk(release, sdk)
        self.assertEqual(release[0]["fp"], before)
        self.assertTrue(release[0]["mvVersion"])
        self.assertIn("VERSION_1_04", release[0]["mvDiff"])
        self.assertNotIn("cleanHash", release[0])
        self.assertEqual(release[1]["mvComparison"], "unpaired")
        self.assertEqual([f["name"] for f in extras], ["added"])

    def test_numeric_and_call_drift(self):
        left = definitions("int rate(){return 2;} int step(){return rate();}")
        right = definitions("int rate(){return 3;} int step(){/* note */return rate();}")
        rate, step = sm.compare_mode(left, right)
        self.assertEqual(rate["kind"], "numbers only")
        self.assertEqual(step["kind"], "same body")
        self.assertEqual(step["inspect"], ["rate"])

    def test_conditional_and_duplicate(self):
        first = definitions("#ifdef X\nint x(){return 0;}\n#endif\n")
        self.assertEqual(sm.compare(first[0], first[0]), "conditional")
        duplicate = definitions("void go(int i){} void go(float f){}")
        self.assertEqual([state for _, _, state in sm.matches(first + duplicate, duplicate)],
                         ["unpaired"] + ["ambiguous"] * 4)

    def test_history(self):
        for value, a, b, trend in ((1, "x", "x", "shared edit"), (1, "x", "y", "diverged"),
                                   (2, "x", "x", "converged")):
            left = definitions("int f(){return 1;}")
            right = definitions(f"int f(){{return {value};}}")
            for f, digest in ((left[0], a), (right[0], b)):
                f.update(cleanHash=digest, drift="different body", local="diagnostic")
            self.assertEqual(sm.compare_mode(left, right)[0]["trend"], trend)

    def test_component_isolation(self):
        a = definitions("void tick(){}")
        b = definitions("void tick(){}", "cgame/example.cpp")
        self.assertTrue(all(kind != "paired" for _, _, kind in sm.matches(a, b)))


if __name__ == "__main__":
    unittest.main()
