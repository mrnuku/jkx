# Copyright (C) 2026 JKX
"""Regression checks for the Academy native command budget and actor receipts."""
from pathlib import Path
import re
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import CONVERT, run_duelist_jobs
from stage_academy_specialists import DEST, local_outputs, SHARED, TASKS


class SpecialistJobs(unittest.TestCase):
    def test_specialist_media(self):
        for scene, declaration, _ in TASKS.values():
            pattern = local_outputs(scene, declaration)
            self.assertTrue(pattern.fullmatch(f"effects/jk3/{scene}_quake_smaller.fx"))
            self.assertEqual(bool(pattern.fullmatch("sound/jk3/arena_npc_shadowtrooper_cloak.wav")), scene == "arena")
            self.assertFalse(pattern.fullmatch("sound/jk3/jk3_arena_npc_shadowtrooper_custom.wav"))

    def test_optional_ignition(self):
        from stage_academy_specialists import validate_export
        sample = "WARNING: ^1jkxQ3Convert: boba_fett has no Academy ignition sample sound/effects/combustfire.mp3"
        complete = "\njkxQ3Convert: exported arena cast\n"
        inactive = "WARNING: ^1jkxQ3Convert: inactive arena cue models/players/rancor/animevents.cfg BOTH_RUN2 17\n"
        validate_export("arena", "exported arena cast", inactive + sample + complete, "test")
        for log in (sample, sample + ".other" + complete, sample + complete + "WARNING: jkxQ3Convert: failed"):
            with self.assertRaises(RuntimeError):
                validate_export("arena", "exported arena cast", log, "test")

    def test_partial_loose_install(self):
        from tempfile import TemporaryDirectory
        from stage_academy_specialists import installed_assets, digest, WORK
        scene, decl, _ = TASKS["arena-actors"]
        pattern = local_outputs(scene, decl)
        shared = "textures/jkx/test.jpg"
        with TemporaryDirectory(dir=WORK) as tmp:
            root = Path(tmp).resolve()
            image = root / shared
            image.parent.mkdir(parents=True)
            image.write_bytes(b"original")
            receipt = {decl: "missing", shared: digest(image)}
            self.assertEqual(installed_assets(root, receipt, pattern), {shared: receipt[shared]})
            with self.assertRaises(ValueError):
                installed_assets(root, {"saves/unknown.save": "missing"}, pattern)
            image.write_bytes(b"edited")
            with self.assertRaises(ValueError):
                installed_assets(root, receipt, pattern)
            self.assertEqual(image.read_bytes(), b"edited")

    def test_arena_multipart_students(self):
        declarations = DEST / TASKS["arena-actors"][1]
        if not declarations.is_file():
            self.skipTest("Academy arena cast is not staged")
        # jedi_random.npc pairs two distinct head|torso|lower combinations per rig.
        cast = declarations.read_text()
        for rig in ("hf", "hm", "kdm", "rm", "tf", "zf"):
            with self.subTest(rig=rig):
                for variant in (1, 2):
                    role = f"jedi_{rig}{variant}"
                    name = f"jk3_arena_npc_{role}"
                    actor = re.search(rf"entityDef\s+{name}\s*\{{([^}}]+)", cast)
                    self.assertIsNotNone(actor)
                    self.assertIn(f'"model" "{name}_model"', actor[1])
                    self.assertTrue((DEST / f"models/jk3/arena_npc_{role}.md5mesh").is_file())

    def test_arena_recovery_clips(self):
        declarations = DEST / TASKS["arena-actors"][1]
        if not declarations.is_file():
            self.skipTest("Academy arena cast is not staged")
        # Animation frame commands close with an indented brace inside the model.
        models = re.findall(r"^model\s+(jk3_arena_npc_\w+_model)\s*\{(.*?)^\}",
                            declarations.read_text(), re.M | re.S)
        required = ("BOTH_KNOCKDOWN1", "BOTH_GETUP1", "BOTH_FORCE_GETUP_B1",
                    "BOTH_GETUP_BROLL_F", "BOTH_GETUP_BROLL_B", "BOTH_GETUP_BROLL_L", "BOTH_GETUP_BROLL_R")
        checked = set()
        for model, body in models:
            if "channel torso" not in body:
                continue
            checked.add(model)
            for name in required:
                with self.subTest(model=model, clip=name):
                    clips = re.findall(rf'(?m)^anim\s+{name}\s+"([^"]+)"', body)
                    self.assertEqual(len(clips), 1)
                    self.assertTrue((DEST / clips[0]).is_file(), clips[0])
        self.assertTrue({"jk3_arena_npc_stormtrooper_model", "jk3_arena_npc_luke_model"} <= checked)

    def test_campaign_cultists_and_reborn(self):
        declarations = DEST / "def/jk3_duelists.def"
        if not declarations.is_file():
            self.skipTest("Academy campaign duelists are not staged")
        # Q3Duelists.inl emits the original Reborn in its own job. Model
        # declarations can share a mesh while retaining different gait clips.
        cast = declarations.read_text() + (DEST / "def/jk3_academy_reborn.def").read_text()
        actors = dict(re.findall(r"entityDef\s+academy_(\w+)\s*\{([^}]+)\}", cast))

        def actor(role, binding, weapon, rank, poses, mesh=None):
            fields = dict(re.findall(r'"(\w+)"\s+"([^"]*)"', actors[role]))
            self.assertEqual(fields["title"], "jk3")
            self.assertEqual(fields["npc_type"], role)
            self.assertEqual(fields["npc_class"], "shadowtrooper" if role.startswith("rebornmaster") else "reborn")
            self.assertEqual(fields["npc_rank"], rank)
            self.assertEqual(fields["npc_weapon"], weapon)
            self.assertEqual(fields["npc_team"], "team_enemy")
            self.assertEqual(fields.get("saber_equipped", "0"), str(int(weapon == "wp_saber")))
            ranged = weapon in ("wp_blaster", "wp_blaster_pistol")
            self.assertEqual(fields["spawnclass"], "jkxStormtrooper" if ranged else "jkxJedi")
            name = "academy_reborn" if binding == "reborn" else f"duelist_{binding}"
            self.assertEqual(fields["model"], f"{name}_model")
            definition = (DEST / f"def/jk3_{name}.def").read_text()
            model = re.search(rf"model\s+{name}_model\s*\{{(.*?)^\}}", definition, re.M | re.S)
            self.assertIsNotNone(model)
            path = f"models/jk3/{'duelist_' + mesh if mesh else name}.md5mesh"
            self.assertIn(f"mesh {path}", model[1])
            self.assertTrue((DEST / path).is_file(), path)
            clips = dict(re.findall(r'anim\s+(\w+)\s+"([^"]+)"', model[1]))
            for pose in poses:
                self.assertIn(pose, clips)
                self.assertTrue((DEST / clips[pose]).is_file(), clips[pose])
            return fields

        def duelist(role, binding, rank, style, known, throw, hilt, offhand=None):
            poses = [f"BOTH_A{style}_T__B_"]
            if style == 6:
                poses.extend(("BOTH_A6_FB", "BOTH_A6_LR"))
            fields = actor(role, binding, "wp_saber", rank, poses)
            self.assertEqual(fields["saber"], hilt)
            self.assertEqual(fields.get("saber2"), offhand)
            self.assertEqual(int(fields["saber_style"]), style)
            self.assertEqual(int(fields["saberStylesKnown"]), known)
            self.assertEqual(int(fields.get("force_saber_throw_level", 0)), throw)

        # assets1.pk3 ext_data/npcs. Numeric suffixes are distinct profiles,
        # including the different ranks on the two all-style Cultists.
        for suffix, style, known, throw, ranks in (
            ("", 1, 2, 1, ("civilian", "ltjg", "ltjg")),
            ("_med", 2, 4, 2, ("crewman", "ensign", "ensign")),
            ("_strong", 3, 8, 2, ("ensign", "ltjg", "ltjg")),
            ("_all", 2, 14, 2, ("crewman", "crewman", "ltjg")),
        ):
            for variant, rank in zip(("", "_throw", "2", "_throw2"), (ranks[0], *ranks)):
                role = f"cultist_saber{suffix}{variant}"
                with self.subTest(role=role):
                    duelist(role, "cultist_saber", rank, style, known, throw if "_throw" in variant else 0, "reborn")

        for row in (
            ("reborn", "reborn", "civilian", 1, 2, 0, "reborn"),
            ("rebornboss", "rebornboss", "lt", 3, 14, 2, "shadowtrooper"),
            ("rebornforceuser", "rebornforceuser", "ensign", 2, 4, 0, "reborn"),
            ("rebornfencer", "rebornforceuser", "ltjg", 1, 2, 2, "reborn"),
            ("rebornacrobat", "rebornforceuser", "crewman", 2, 4, 0, "reborn"),
            ("reborn_new", "reborn_new", "ltcomm", 2, 14, 2, "reborn_new"),
            ("reborn_new2", "reborn_new2", "lt", 2, 14, 2, "shadowtrooper"),
            ("reborn_dual", "reborn_dual", "ltcomm", 6, 64, 2, "reborn", "reborn"),
            ("reborn_dual2", "reborn_new2", "lt", 6, 64, 2, "reborn", "reborn"),
            ("reborn_staff", "reborn_dual", "ltcomm", 7, 128, 2, "dual_1"),
            ("reborn_staff2", "reborn_new2", "lt", 7, 128, 2, "dual_1"),
            ("rebornmaster", "rebornmaster", "captain", 3, 14, 3, "rebornmaster"),
            ("rebornmasterdual", "rebornmaster", "captain", 6, 64, 3, "shadowtrooper", "shadowtrooper"),
            ("rebornmasterstaff", "rebornmaster", "captain", 7, 128, 3, "dual_1"),
        ):
            with self.subTest(role=row[0]):
                duelist(*row)

        for role, weapon, rank, mesh, pose, powers in (
            ("cultist_destroyer", "wp_melee", "ltcomm", None, "BOTH_FORCE_RAGE", (0, 0, 0)),
            ("cultist_grip", "wp_melee", "captain", None, "BOTH_FORCEGRIP_HOLD", (2, 0, 0)),
            ("cultist_drain", "wp_melee", "captain", "cultist_destroyer", "BOTH_FORCE_DRAIN_HOLD", (0, 3, 0)),
            ("cultist_lightning", "wp_melee", "captain", None, "BOTH_FORCELIGHTNING_HOLD", (0, 0, 3)),
            ("cultist", "wp_blaster", "ltcomm", "cultist_grip", "idle", (1, 1, 1)),
            ("cultistcommando", "wp_blaster_pistol", "ltcomm", "cultist_grip", "idle", (0, 0, 0)),
        ):
            with self.subTest(role=role):
                fields = actor(role, role, weapon, rank, (pose,), mesh)
                self.assertNotIn("saber", fields)
                self.assertNotIn("saber2", fields)
                self.assertEqual(tuple(int(fields.get(f"force_{power}_level", 0))
                                       for power in ("grip", "drain", "lightning")), powers)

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

    def test_arena_cultists_and_reborn(self):
        path = DEST / TASKS["arena-actors"][1]
        if not path.is_file():
            self.skipTest("Academy arena cast is not staged")
        cast = path.read_text()
        actors = dict(re.findall(r"entityDef\s+jk3_arena_npc_(\w+)\s*\{([^}]+)\}", cast))

        def profile(role, weapon):
            fields = dict(re.findall(r'"(\w+)"\s+"([^"]*)"', actors[role]))
            self.assertEqual(fields["npc_type"], role)
            self.assertEqual(fields["npc_weapon"].lower(), weapon)
            model = re.search(rf"model\s+{re.escape(fields['model'])}\s*\{{(.*?)^\}}", cast, re.M | re.S)
            self.assertIsNotNone(model, role)
            if weapon == "wp_melee":
                for clip in ("BOTH_MELEE1", "BOTH_MELEE2"):
                    self.assertIn(clip.lower(), model[1].lower())
            return fields

        for suffix, style, throw in (("", 1, 1), ("_med", 2, 2), ("_strong", 3, 2), ("_all", 2, 2)):
            for variant in ("", "2", "_throw", "_throw2"):
                role = f"cultist_saber{suffix}{variant}"
                with self.subTest(role=role):
                    fields = profile(role, "wp_saber")
                    self.assertEqual(int(fields["saberAnimLevel"]), style)
                    self.assertEqual(int(fields["force_saberthrow_level"]), throw if "_throw" in variant else 0)
                    self.assertEqual(fields["saber"], "reborn")

        profile("cultist", "wp_blaster")
        for power in ("drain", "grip", "lightning", "destroyer"):
            fields = profile(f"cultist_{power}", "wp_melee")
            if power != "destroyer":
                self.assertGreater(int(fields[f"force_{power}_level"]), 0)

        for suffix in ("", "boss", "acrobat", "fencer", "forceuser", "_new", "_new2", "_dual", "_dual2",
                       "_staff", "_staff2", "master", "masterdual", "masterstaff"):
            with self.subTest(suffix=suffix):
                fields = profile("reborn" + suffix, "wp_saber")
                self.assertTrue(fields["saber"])
                self.assertEqual("saber2" in fields, "dual" in suffix)
                if "dual" in suffix or "staff" in suffix:
                    self.assertEqual(fields["saberAnimLevel"], "5")

    def test_boss_media(self):
        for title, filename, bindings in (
            ("jk3", "jk3_duelists", {
                "academy_tavion_scepter": ("beamWarmup", "slamWarmup", "scepterSlam", "scepterImpact"),
                "academy_tavion_sith_sword": ("sword", "swordRecharge", "swordInvincibility"),
                "academy_dkothos": ("kothosRecharge",),
                "academy_vkothos": ("kothosRecharge",),
                "academy_rosh_dark": ("kothosRecharge",),
            }),
            ("jk2", "jk2_galak_mech", {
                "galak_mech_bindings": ("warmup", "beam", "small", "explode", "death"),
            }),
        ):
            with self.subTest(title=title):
                path = DEST / "def" / f"{filename}.def"
                if not path.is_file():
                    self.skipTest(f"{title} actors not staged")
                actors = dict(re.findall(r"entityDef\s+(\w+)\s*\{([^}]+)\}", path.read_text()))
                if title == "jk3":
                    for part in ("joint", "origin", "axis"):
                        self.assertIn(f'"sword_weapon_{part}"', actors["academy_tavion_sith_sword"])
                    for role in ("academy_shadowtrooper", "academy_shadowtrooper2"):
                        for cue in ("cloak", "decloak"):
                            self.assertIn(f'"snd_{cue}" "duelist_{cue}"', actors[role])
                materials = (DEST / f"materials/{title}/boss.mtr").read_text()
                for image in re.findall(r"^map (\S+)", materials, re.M):
                    self.assertTrue((DEST / image).is_file(), image)
                for role, cues in bindings.items():
                    fields = dict(re.findall(r'"fx_(\w+)" "([^"]+)"', actors[role]))
                    for cue in cues:
                        graph = (DEST / (fields[cue] + ".fx")).read_text()
                        self.assertIn(f"effect {fields[cue]}\n", graph)
                        for material in re.findall(r'material "([^"]+/boss/[^"]+)"', graph):
                            self.assertIn(material + "\n{", materials)

    def test_arena_model_events(self):
        path = DEST / TASKS["arena-actors"][1]
        if not path.is_file():
            self.skipTest("Academy arena cast is not staged")
        models = dict(re.findall(r"^model jk3_arena_npc_(\w+)_model \{(.*?)^\}", path.read_text(), re.M | re.S))
        for role in ("stormtrooper", "stormtrooper2", "cultist", "cultist_saber", "reborn_new", "reborn_new2",
                     "tusken", "luke"):
            with self.subTest(role=role):
                body = models[role]
                poses = re.findall(r"^anim (\w+) ", body, re.M)
                self.assertEqual(poses.count("BOTH_ATTACK4"), 1)
                self.assertLess(poses.index("BOTH_DEATH1"), poses.index("BOTH_ATTACK4"))
                if role.startswith("stormtrooper"):
                    self.assertIn("frame 14 sound_lower jk3/anim/player/bodyfall_human\n"
                                  "frame 14 sound_lower jk3/anim/chars/stormtrooper/bodyfall_trooper", body)
                else:
                    self.assertNotIn("chars/stormtrooper/bodyfall_trooper", body)
                if role.startswith(("cultist", "reborn_new")):
                    self.assertEqual(body.count("frame 38 sound_upper jk3/anim/chars/reborn1/misc/victory1\n"), 1)
                    self.assertNotIn("sound_upper jk3/anim/weapons/saber/saberspinoff", body)
                if role == "tusken":
                    self.assertGreater(poses.index("BOTH_TUSKENTAUNT1"), poses.index("BOTH_ATTACK4"))
                    self.assertIn("frame 7 sound_upper jk3/npc/tusken/anger", body)

    def test_arena_named_duelists(self):
        path = DEST / TASKS["arena-actors"][1]
        if not path.is_file():
            self.skipTest("Academy arena cast is not staged")
        cast = path.read_text()
        actors = dict(re.findall(r"entityDef\s+jk3_arena_npc_(\w+)\s*\{([^}]+)\}", cast))
        destroyer = dict(re.findall(r'"(\w+)" "([^"]+)"', actors["cultist_destroyer"]))
        self.assertIn('anim BOTH_FORCE_RAGE "', cast.split("model " + destroyer["model"] + " {", 1)[1].split("\nentityDef ", 1)[0])
        self.assertTrue((DEST / (destroyer["snd_destroyer_loop"] + ".wav")).is_file())
        explosion = actors[destroyer["def_destroyer_damage"].removeprefix("jk3_arena_npc_")]
        for key, value in (("damage", 200), ("radius", 512), ("arenaSplash", 1)):
            self.assertIn(f'"{key}" "{value}"', explosion)
        hilts = set(re.findall(r"entityDef\s+jk3_saber_(\w+)", (DEST / "def/jk3_sabers.def").read_text()))
        profiles = {}
        for role in ("luke", "desann", "tavion", "tavion_new", "tavion_scepter", "tavion_sith_sword", "kyle", "alora",
                     "alora_dual", "shadowtrooper", "shadowtrooper2", "jedi", "jedi2", "jedimaster", "jeditrainer"):
            with self.subTest(role=role):
                fields = dict(re.findall(r'"(\w+)"\s+"([^"]*)"', actors[role]))
                profiles[role] = fields
                self.assertEqual(fields["npc_type"], role)
                self.assertEqual(fields["npc_weapon"], "wp_saber")
                self.assertIn(fields["saber"], hilts)
                if "saber2" in fields:
                    self.assertIn(fields["saber2"], hilts)
                model = re.search(rf"model\s+{re.escape(fields['model'])}\s*\{{(.*?)^\}}", cast, re.M | re.S)
                self.assertIsNotNone(model)
                for side in ("LEFT", "RIGHT"):
                    for phase in ("STOP", "FLIP"):
                        pose = f"BOTH_WALL_RUN_{side}_{phase}"
                        clips = re.findall(rf'anim {pose} "([^"]+)"', model[1])
                        self.assertEqual(len(clips), 1, pose)
                        self.assertTrue((DEST / clips[0]).is_file(), pose)
                if role.startswith("shadowtrooper"):
                    for cue in ("snd_cloak", "snd_decloak"):
                        self.assertTrue((DEST / (profiles[role][cue] + ".wav")).is_file())
                    for action in ("CLING", "DROP"):
                        clip = re.search(rf'anim BOTH_CEILING_{action} "([^"]+)"', model[1])
                        self.assertIsNotNone(clip)
                        self.assertTrue((DEST / clip[1]).is_file())
        self.assertEqual(profiles["alora"]["npc_class"], "reborn")
        self.assertEqual(profiles["alora_dual"]["npc_class"], "alora")
        self.assertEqual(profiles["alora_dual"]["saber2"], "single_4")
        self.assertEqual(profiles["tavion_sith_sword"]["npc_class"], "desann")
        scepter = profiles["tavion_scepter"]
        self.assertEqual(scepter["model"], profiles["tavion_new"]["model"])
        self.assertEqual(scepter["npc_class"], "reborn")
        self.assertEqual(scepter["health"], "400")
        self.assertEqual(scepter["saber"], "tavion")
        self.assertEqual(scepter["saberAnimLevel"], "5")
        self.assertEqual(scepter["npc_weapons_list"], "wp_saber")
        self.assertEqual(profiles["jedimaster"]["saber"], "dual_3")
        self.assertIn("snd_pushed1", profiles["luke"])
        self.assertIn("snd_victory1", profiles["kyle"])
        self.assertIn("snd_anger1", profiles["tavion"])
        self.assertIn('"snd_victory1"', actors["boba_fett"])
        for token in ("choke2", "suspicious5", "pain25"):
            self.assertIn(f'"snd_{token}"', actors["stormtrooper"])
        for token in ("ffwarn", "pushfail", "gloat1", "confuse1"):
            self.assertIn(f"snd_{token}", profiles["jedi"])
        self.assertNotIn("snd_jdetected1", profiles["luke"])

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
            for role in ("mouse", "remote_sp", "remote", "seeker", "unowned"):
                for folder, ext in (("models", "lwo"), ("materials", "mtr"), ("textures", "jpg")):
                    name = f"{folder}/jk3/arena_npc_{role}.{ext}"
                    self.assertEqual(bool(owned.fullmatch(name)), task == "arena-actors" and role != "unowned")
            self.assertTrue(owned.fullmatch(f"sound/jk3_{scene}_npc_wampa.sndshd"))
            self.assertEqual(bool(owned.fullmatch("sound/jk3_arena_r2d2.sndshd")), task == "arena-actors")
            self.assertTrue(owned.fullmatch(f"models/jk3/{scene}_npc_wampa.md5mesh"))
            self.assertFalse(owned.fullmatch("def/jk3_duelists.def"))
            self.assertEqual(bool(owned.fullmatch("sound/jk3/arena_r5d2_pain25.wav")), task == "arena-actors")
            self.assertFalse(owned.fullmatch("models/jk3/anims/v2_abcd/clips"))
            self.assertTrue(SHARED.fullmatch("models/jk3/anims/v2_abcd/clips"))


if __name__ == "__main__":
    unittest.main()
