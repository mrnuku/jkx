# Copyright (C) 2026 JKX
"""Verify the JK2MP single-flare rule without running a match."""
import unittest

from jkx_mp_prediction import check_clash_frames


def receipt(contact, present, point):
    return (f"JKX_CLASH_RECEIPT contact={contact} present={present}\n"
            f"JKX_CLASH slot=1 life=2 contact={contact} point={point}\n")


def draw(point, age=0):
    return f"JKX_CLASH_DRAW age={age} point={point}\n"


class ClashFrames(unittest.TestCase):
    first = receipt(21360, 21888, "A")
    together = first + receipt(21376, 21888, "B")
    later = receipt(21376, 21904, "B")

    def test_latest_point_per_frame(self):
        self.assertEqual(check_clash_frames(self.first + draw("A"), 21360, 21710), 1)
        self.assertEqual(check_clash_frames(self.together + draw("B"), 21360, 21710), 1)
        both = self.first + draw("A") + self.later + draw("B")
        self.assertEqual(check_clash_frames(both, 21360, 21710), 2)

    def test_missing_stale_and_expired(self):
        for log in (self.first, self.together + draw("A"), self.first + self.later + draw("B"),
                    self.first + draw("A", 100), self.first + draw("A") + self.later):
            with self.subTest(log=log), self.assertRaises(RuntimeError):
                check_clash_frames(log, 21360, 21710)


if __name__ == "__main__":
    unittest.main()
