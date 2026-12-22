"""Regression checks for the Academy native command budget and actor receipts."""
from pathlib import Path
import re
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import CONVERT, run_duelist_jobs
from stage_academy_specialists import DEST, local_outputs, SHARED, TASKS


class SpecialistJobs(unittest.TestCase):
    def test_arena_saber_profiles(self):
        declarations = DEST / TASKS["arena-actors"][1]
        if not declarations.is_file():
            self.skipTest("Academy arena cast is not staged")
        actors = dict(re.findall(r"entityDef\s+jk3_arena_npc_(\w+)\s*\{([^}]+)\}", declarations.read_text()))
        fields = ("rank", "force_jump_level", "saber_defense", "saber_offense", "saberAnimLevel")
        expected = {
            "boba_fett": (7, 3, 0, 0, 0),
            "cultist_saber": (0, 1, 3, 1, 1),
            "reborn_new": (5, 3, 3, 3, 2),  # Last of three authored styles.
            "reborn_dual": (5, 3, 3, 3, 5),
            "reborn_staff": (5, 3, 3, 3, 5),
        }
        powers = ("push", "pull", "grip", "drain", "lightning", "heal", "speed", "rage",
                  "absorb", "protect", "sight", "mindtrick", "saberthrow")
        # assets1.pk3 ext_data/npcs. Absent levels remain unlearned.
        ranks = {
            "boba_fett": (0,) * len(powers),
            "cultist_saber": (0,) * len(powers),
            "reborn_new": (3, 2, 3, 2, 1, 0, 3, 2, 0, 0, 2, 0, 2),
            "reborn_dual": (3, 2, 2, 2, 1, 0, 3, 2, 0, 0, 2, 0, 2),
            "reborn_staff": (3, 2, 2, 2, 1, 0, 3, 2, 0, 0, 2, 0, 2),
        }
        for role, values in expected.items():
            with self.subTest(role=role):
                stats = dict(re.findall(r'"(\w+)"\s+"(-?\d+)"', actors[role]))
                self.assertEqual(tuple(stats.get(key) for key in fields), tuple(map(str, values)))
                self.assertEqual(tuple(stats.get(f"force_{power}_level") for power in powers),
                                 tuple(map(str, ranks[role])))
                if role != "boba_fett":
                    for cue in ("combat", "taunt", "gloat"):
                        for variant in range(1, 4):
                            self.assertIn(f'"snd_{cue}{variant}"', actors[role])

    def test_arena_force_gestures(self):
        declarations = DEST / TASKS["arena-actors"][1]
        if not declarations.is_file():
            self.skipTest("Academy arena cast is not staged")
        cast = declarations.read_text()
        for role in ("reborn_new", "reborn_dual", "reborn_staff", "cultist_saber"):
            with self.subTest(role=role):
                model = re.search(rf"model\s+jk3_arena_npc_{role}_model\s*\{{(.*?)^\}}", cast, re.M | re.S)
                self.assertIsNotNone(model)
                clips = dict(re.findall(r'anim\s+(\w+)\s+"([^"]+)"', model[1]))
                for pose in ("BOTH_FORCEPUSH", "BOTH_FORCEPULL", "BOTH_FORCEGRIP_HOLD", "BOTH_FORCELIGHTNING_HOLD"):
                    self.assertIn(pose, clips)
                    self.assertTrue((DEST / clips[pose]).is_file(), clips[pose])

    def test_arena_hilt_sockets(self):
        declarations = DEST / TASKS["arena-actors"][1]
        if not declarations.is_file():
            self.skipTest("Academy arena cast is not staged")
        cast = declarations.read_text()
        sabers = (DEST / "def/jk3_sabers.def").read_text()
        for role, expected in (("reborn_new", [1]), ("reborn_dual", [1, 1]),
                               ("reborn_staff", [2]), ("cultist_saber", [1])):
            with self.subTest(role=role):
                profile = re.search(rf"entityDef\s+jk3_arena_npc_{role}\s*\{{([^}}]+)", cast)
                self.assertIsNotNone(profile)
                actor = (DEST / f"models/jk3/arena_npc_{role}.md5mesh").read_text()
                hilts = dict(re.findall(r'"saber(2?)"\s+"([^"]+)"', profile[1]))
                self.assertEqual(len(hilts), len(expected))
                for slot, blades in enumerate(expected):
                    self.assertIn('"lhang_tag_bone"' if slot else '"rhang_tag_bone"', actor)
                    name = re.escape(hilts["2" if slot else ""])
                    definition = re.search(rf"entityDef\s+jk3_saber_{name}\s*\{{([^}}]+)", sabers)
                    self.assertIsNotNone(definition)
                    model = re.search(r'"hilt"\s+"([^"]+)"', definition[1])
                    self.assertIsNotNone(model)
                    mesh = re.search(rf"model\s+{re.escape(model[1])}\s*\{{\s*mesh\s+(\S+)", sabers)
                    self.assertIsNotNone(mesh)
                    joints = (DEST / mesh[1]).read_text().split("joints {", 1)[-1].split("}", 1)[0]
                    for blade in range(1, blades + 1):
                        joint = re.search(rf'"blade{blade}_joint"\s+"([^"]+)"', definition[1])
                        self.assertIsNotNone(joint)
                        self.assertIn(f'"{joint[1]}"', joints)
                        self.assertIn(f'"blade{blade}_axis"', definition[1])
                        self.assertIn(f'"blade{blade}_origin"', definition[1])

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
