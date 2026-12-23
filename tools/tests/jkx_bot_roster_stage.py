"""Protect custom staged bot definitions during a native roster refresh."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from stage_jk2_bots import numbered_voice_refresh, roster_refresh


class BotRefresh(unittest.TestCase):
    def test_profile(self):
        old = b'entityDef jk2mp_roster {\n}\nentityDef "jk2mp_bot_Luke" {\n"reflex" "200"\n}\n'
        new = old.replace(b'"reflex"', b'"personality" "botfiles/luke.jkb"\n"gender" "male"\n"reflex"')
        self.assertTrue(roster_refresh(old, new, 1))
        self.assertFalse(roster_refresh(old.replace(b"200", b"100"), new, 1))
        self.assertFalse(roster_refresh(old, new.replace(b"Luke", b"Kyle"), 1))
        self.assertFalse(roster_refresh(old, new, 2))

    def test_voice(self):
        old = b'"snd_death" "jk2mp/voice/Luke/death"\n'
        new = old + b'"snd_death1" "jk2mp/voice/Luke/death1"\n'
        self.assertTrue(numbered_voice_refresh(old, new))
        self.assertFalse(numbered_voice_refresh(old.replace(b"Luke", b"Kyle"), new))
        self.assertFalse(numbered_voice_refresh(old, new.replace(b"death1", b"taunt1")))


if __name__ == "__main__":
    unittest.main()
