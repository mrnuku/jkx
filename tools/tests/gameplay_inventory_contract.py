# Copyright (C) 2026 JKX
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

    def test_reference_declarators(self):
        source = b"""struct State {
    const Dict &Get(int slot);
    Dict &values;
    void (&callback)(int);
};
const Dict &State::Get(int slot) { return values; }
Dict &&Take(Dict &&input) { return static_cast<Dict &&>(input); }
"""
        with patch.object(Path, "read_bytes", return_value=source):
            entries = audit.index("State.cpp")
        self.assertIn((2, "prototype", "Get", 2), entries)
        self.assertEqual({name for _, kind, name, _ in entries if kind == "field"}, {"values", "callback"})
        self.assertIn((6, "function", "State::Get", 6), entries)
        self.assertIn((7, "function", "Take", 7), entries)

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
        with patch.object(Path, "is_file", return_value=True), patch.object(
            audit, "lines", return_value=["// Actor::Hit", "void Actor::Hit() {}"]
        ):
            for line, valid in ((0, False), (1, False), (2, True)):
                entry = f"[`Actor::Hit`](../../actor.cpp#L{line})"
                self.assertEqual(not audit.check_links(entry, data), valid)
            self.assertTrue(audit.check_links("[call](../../actor.cpp#L3)", data))

    def test_symbol_link_survives_line_moves_and_rejects_ambiguity(self):
        link = '[Hit](../../src/Actor.cpp "Actor::Hit")'
        for line in (22, 400):
            data = {"src/Actor.cpp": [(line, "function", "Actor::Hit", line)]}
            self.assertEqual(audit.expand_symbols(link, data), f"[Hit](../../src/Actor.cpp#L{line})")
        data["src/Actor.cpp"].append((410, "function", "Actor::Hit", 410))
        with self.assertRaises(ValueError):
            audit.expand_symbols(link, data)
        self.assertEqual(audit.expand_symbols(link.replace("::Hit", "::Hit@2"), data),
                         "[Hit](../../src/Actor.cpp#L410)")


if __name__ == "__main__":
    unittest.main()
