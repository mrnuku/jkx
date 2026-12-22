"""Regression checks for the Academy native command budget and actor receipts."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import CONVERT, run_duelist_jobs
from stage_academy_specialists import local_outputs, SHARED, TASKS


class SpecialistJobs(unittest.TestCase):
    def test_audio_and_gait_batches(self):
        for count in (0, 1, 12, 13, 42):
            calls = []
            jobs = [CONVERT + ["sound", "Jedi Academy/GameData/base", "probe.wav", str(i)]
                    for i in range(count)]
            if jobs:
                jobs[-1] = CONVERT + ["skeletal-clip", "base", "mesh", "gla", "idle", "BOTH_STAND1", "0", "anatomical"]
            run_duelist_jobs(lambda label, args: calls.append((label, args)), "test", jobs)
            self.assertEqual(len(calls), (count + 11) // 12)
            for i, (name, args) in enumerate(calls):
                self.assertEqual(name, f"test-{12 * i}")
                self.assertEqual(args, [item for job in jobs[i * 12:i * 12 + 12] for item in job] + ["+quit"])

    def test_campaign_and_arena_ownership(self):
        for task, (scene, declaration, _) in TASKS.items():
            owned = local_outputs(scene, declaration)
            self.assertTrue(owned.fullmatch(declaration))
            self.assertTrue(owned.fullmatch(f"sound/jk3_{scene}_npc_wampa.sndshd"))
            self.assertEqual(bool(owned.fullmatch("sound/jk3_arena_r2d2.sndshd")), task == "arena-actors")
            self.assertTrue(owned.fullmatch(f"models/jk3/{scene}_npc_wampa.md5mesh"))
            self.assertFalse(owned.fullmatch("def/jk3_duelists.def"))
            self.assertEqual(bool(owned.fullmatch("sound/jk3/arena_r5d2_pain25.wav")), task == "arena-actors")
            self.assertFalse(owned.fullmatch("models/jk3/anims/v2_abcd/clips"))
            self.assertTrue(SHARED.fullmatch("models/jk3/anims/v2_abcd/clips"))


if __name__ == "__main__":
    unittest.main()
