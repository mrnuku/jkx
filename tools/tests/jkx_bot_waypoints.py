"""Exercise route import without depending on installed retail archives."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from stage_jk2_arena import import_waypoints

WORLD = 'Version 2\r\n{\r\n"classname" "worldspawn"\r\n}\r\n'
ROUTE = (b"levelflags 3\r\n0 0 0.000000 (10 -12 24.125) { 2-1 } 50.000000\r\n"
         b"1 16384 0 (60 -12 24.125) { } 10\r\n2 65536 8 (70 -12 24.125) { 0 } 0\r\n")


class Waypoints(unittest.TestCase):
    def test_links(self):
        text = import_waypoints(WORLD, ROUTE)
        self.assertIn('"bot_levelFlags" "3"', text)
        self.assertEqual(text.count('"classname" "bot_waypoint"'), 3)
        self.assertEqual(text.count('"target"'), 2)
        self.assertIn('"target" "wp_1"\r\n"target1" "wp_2"\r\n"forceJump1" "1"', text)
        self.assertIn('"flags" "65536"\r\n"weight" "8"', text)
        self.assertIn('"origin" "10 -12 24.125"', text)
        self.assertNotIn("\n", text.replace("\r\n", ""))

    def test_preserve_editor_changes(self):
        edited = import_waypoints(WORLD, ROUTE).replace("24.125", "80").replace("wp_2", "my_goal")
        self.assertEqual(import_waypoints(edited, ROUTE), edited)
        empty = WORLD.replace('}', '"bot_levelFlags" "0"\r\n}')
        self.assertEqual(import_waypoints(empty, ROUTE), empty)

    def test_invalid_source(self):
        for bad in (b"", ROUTE.replace(b"2-1", b"3"), ROUTE.replace(b"1 16384", b"0 16384"),
                    ROUTE.replace(b"2-1", b"2 " * 33)):
            with self.assertRaises(ValueError):
                import_waypoints(WORLD, bad)
        with self.assertRaises(ValueError):
            import_waypoints(WORLD + '{"name" "wp_1"}', ROUTE)


if __name__ == "__main__":
    unittest.main()
