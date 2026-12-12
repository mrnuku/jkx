"""Run from the checkout with the same parser dependencies as gameplay_inventory.py."""

from pathlib import Path
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from jkx import gameplay_inventory as audit


class InventoryContract(unittest.TestCase):
    def tearDown(self):
        audit.lines.cache_clear()

    def test_member_storage(self):
        source = b"""
struct Actor {
    int health, armor;
    const Actor *Owner() const;
    void (*callback)(int);
    void Hit(int amount) { health -= amount; }
};
"""
        with patch.object(Path, "read_bytes", return_value=source):
            entries = audit.index("Actor.h")
        self.assertEqual({name for _, kind, name, _ in entries if kind == "field"},
                         {"health", "armor", "callback"})
        self.assertIn((4, "prototype", "Owner", 4), entries)
        self.assertIn((6, "function", "Hit", 6), entries)

    def test_source_links(self):
        data = {"actor.cpp": [(2, "function", "Actor::Hit", 2)]}
        report = Path("test.md")
        with patch.object(Path, "is_file", return_value=True), patch.object(
            audit, "lines", return_value=["// Actor::Hit", "void Actor::Hit() {}"]
        ):
            for line, valid in ((0, False), (1, False), (2, True)):
                entry = f"[`Actor::Hit`](../../actor.cpp#L{line})"
                with patch.object(Path, "read_text", return_value=entry):
                    self.assertEqual(not audit.refresh(report, data, False), valid)
            with patch.object(Path, "read_text", return_value="[call](../../actor.cpp#L3)"):
                self.assertTrue(audit.refresh(report, data, False))


if __name__ == "__main__":
    unittest.main()
