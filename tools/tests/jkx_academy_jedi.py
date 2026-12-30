# Copyright (C) 2026 JKX
"""Verify the native Academy combat roster in the shared staged runtime."""
from pathlib import Path
import re


def check_droid(game, profiles, name, fields, spawnclass, sabers):
    assert fields["spawnclass"] == spawnclass, name
    model = fields["model"]
    if name in ("mouse", "remote_sp", "seeker_npc"):
        assert model.endswith(".lwo") and (game / model).is_file()
        if name != "mouse":
            assert fields["flying"] == "1" and fields["use_aas"] == "aas_probe"
        if name == "remote_sp":
            assert fields["def_remote_bolt"] == "academy_remote_bolt"
        elif name == "seeker_npc":
            assert fields["npc_class"] == "seeker" and fields["def_seeker_bolt"] == "academy_seeker_projectile"
            assert fields["npc_weapon"] == "wp_bot_laser" and fields["npc_move_type"] == "flyswim"
            assert fields["npc_team"] == "team_player" and fields["npc_enemy_team"] == "team_enemy"
            assert fields["mins"] == "-8 -8 -24" and fields["maxs"] == "8 8 8"
            assert fields["health"] == "100" and fields["fly_speed"] == "500"
            assert fields["hfov"] == "160" and fields["vfov"] == "22" and fields["aim"] == "1"
            assert fields["snd_hiss"] == "duelist_droid_seeker_hiss"
            assert model == "models/jk3/duelist_droid_remote_sp.lwo"
        return
    # Droid models and their frame commands are inline in jk3_duelists.def.
    decl = re.search(rf"^model {re.escape(model)} \{{\n(.*?)(?=^(?:model |entityDef |\Z))", profiles, re.M | re.S)[1]
    assert (game / re.search(r"^mesh (\S+)", decl, re.M)[1]).is_file()
    clips = ["idle"]
    if name == "assassin_droid":
        assert fields["weapon_attack"] == "e11" and "frame 2 ai_attack weapon rhand" in decl
        clips += ["walk", "run", "ranged_attack"]
    elif name.startswith("saber_droid"):
        assert fields["saber"] == "droid" and fields["saber"] in sabers
        assert fields["saber_hand"] and len(fields["saber_hand_origin"].split()) == 3
        assert len(fields["saber_hand_axis"].split()) == 9
        assert fields["health"] == ("300" if name == "saber_droid" else "50")
        clips += ["walk", "run", "BOTH_TURNON", "BOTH_TURNOFF", "BOTH_A2_TR_BL",
                  "BOTH_A1_BL_TR", "BOTH_A1__L__R", "BOTH_A3__L__R"]
    elif name in ("sentry", "probe", "interrogator"):
        assert fields["flying"] == "1" and fields["use_aas"] == ("aas48" if name == "sentry" else "aas_probe")
    else:
        assert fields["use_aas"] == "aas32" and fields["can_pickup_weapons"] == "0"
    for clip in clips:
        path = re.search(rf'^anim {clip} "([^"]+)"', decl, re.M)[1]
        assert (game / path).is_file(), (name, clip)


def roster():
    game = Path(__file__).resolve().parents[2] / ".install/jkx"
    defs = game / "def"
    profiles = (defs / "jk3_academy_reborn.def").read_text() + (defs / "jk3_duelists.def").read_text()
    sabers = set(re.findall(r"entityDef jk3_saber_(\w+)", (defs / "jk3_sabers.def").read_text()))
    infantry = {"tusken": "tusken_staff", "tuskensniper": "tusken_rifle", "noghri": "noghri_stick",
                "gran": "thermal", "gran2": "thermal", "saboteursniper": "disruptor",
                "hazardtrooper": "repeater", "hazardtrooperofficer": "flechette",
                "hazardtrooperconcussion": "concussion", "rockettrooper2": "rocket",
                "rockettrooper2officer": "repeater", "boba_fett": "e11"}
    original_infantry = set(infantry)
    infantry.update(stormtrooper2="e11", stofficer="flechette", stofficeralt="flechette",
                    stcommander="repeater", stormpilot="blaster_pistol", snowtrooper="e11",
                    swamptrooper="flechette", swamptrooper2="repeater", imperial="blaster_pistol",
                    impofficer="e11", impcommander="e11", impworker="blaster_pistol", rockettrooper="rocket",
                    saboteur="e11", saboteurpistol="blaster_pistol", saboteurcommando="e11",
                    cultist="e11", cultistcommando="blaster_pistol")
    alt_fire = {"tuskensniper", "saboteursniper", "boba_fett", "stofficeralt", "impcommander", "cultist",
                "saboteur", "saboteurcommando"}
    civilians = {"jawa": 150, "jawa_armed": 100, "ugnaught": 200, "ugnaught2": 200}
    droids = dict.fromkeys(("r2d2", "r2d2_imp", "r5d2", "r5d2_imp"), "jkxGroundDroid")
    droids.update(gonk="jkxGonk", probe="jkxImperialProbe", sentry="jkxSentry", interrogator="jkxInterrogator",
                  mouse="jkxMouseDroid", remote_sp="jkxRemote", seeker_npc="jkxNPC", assassin_droid="jkxStormtrooper",
                  saber_droid="jkxJedi", saber_droid_training="jkxJedi")
    pairs = {}
    for key, role in (("storm_pair", "stormtrooper"), ("ugnaught_pair", "ugnaught"), ("jedi_pair", "jedi")):
        pairs[key] = {"title": "jk3", "spawn_variants": "2"}
        pairs[key + "_1"] = {"inherit": "academy_" + role + "2"}
        pairs[key + "_2"] = {"inherit": "academy_" + role}
    pairs["shadow_pair"] = {"title": "jk3", "spawn_variants": "2"}
    pairs["shadow_pair_1"] = {"inherit": "academy_shadowtrooper"}
    pairs["shadow_pair_2"] = {"inherit": "academy_shadowtrooper2"}
    pairs["storm_pair_2"]["voice_profile"] = "st1"
    infantry_models = {}
    seen = set()
    sight_ranges = {}
    actors = {}
    models = set()
    for name, body in re.findall(r"entityDef academy_(\w+)\s*\{([^}]*)\}", profiles):
        fields = dict(re.findall(r'"([^"]+)" "([^"]*)"', body))
        assert name not in seen, name
        seen.add(name)
        if name in ("scepter_held", "remote_bolt"):
            continue
        if name in pairs:
            assert fields == pairs[name], name
            continue
        assert fields["npc_type"] == ("seeker" if name == "seeker_npc" else name) and fields["title"] == "jk3"
        if name in droids:
            check_droid(game, profiles, name, fields, droids[name], sabers)
            continue
        assert fields["inherit"] == "humanoid_death"
        if float(fields["vis_range"]) != 1024:
            sight_ranges[name] = float(fields["vis_range"])
        if name in infantry or name in civilians:
            if name in civilians:
                jawa = name.startswith("jawa")
                armed = name == "jawa_armed"
                assert fields["spawnclass"] == "jkxNPC" and fields["team"] == "2"
                assert fields["npc_class"] == ("jawa" if jawa else "ugnaught")
                assert fields["npc_team"] == "team_neutral"
                assert fields["npc_enemy_team"] == ("team_free" if jawa else "team_player")
                assert fields["weapon_attack"] == ("jawa" if armed else "none")
                assert fields.get("weapon_none", "0") == str(int(not armed))
                assert fields["action_rangedAttack"] == str(int(armed))
                assert fields["health"] == "10" and fields["walk_speed"] == "55"
                assert int(fields["run_speed"]) == civilians[name]
            else:
                assert fields["spawnclass"] == "jkxStormtrooper" and fields["team"] == "1"
                assert fields["weapon_attack"] == infantry[name], name
                assert fields.get("alt_fire", "0") == str(int(name in alt_fire)), name
                if name in ("saboteur", "saboteurcommando"):
                    # The invalid WP_BLASTER_RIFLE leaves the team fallback active.
                    assert "npc_weapon" not in fields
                if name in ("cultist", "cultistcommando"):
                    assert fields["npc_class"] == "reborn"
                    assert fields["force_jump_level"] == ("3" if name == "cultist" else "2")
            if name in ("gran", "gran2"):
                assert fields["owns_thermal"] == fields["owns_melee"] == "1"
            model = fields["model"].removesuffix("_model")
            decl = (defs / f"jk3_{model}.def").read_text()
            assert "frame 2 ai_attack weapon rhand" in decl
            clips = ["ranged_attack", "walk", "run", "idle", "pain", "death"]
            if name == "cultistcommando":
                assert fields["npc_weapon"] == "wp_blaster_pistol" and fields["npc_rank"] == "ltcomm"
                clips.append("BOTH_GUNSIT1")
                assert re.search(r'^anim BOTH_GUNSIT1 "[^"]+"\s*\{\s*frame 2 ai_attack weapon rhand\s*\}', decl, re.M)
            if name in civilians:
                clips += ["BOTH_COWER1", "BOTH_COWER1_START", "BOTH_COWER1_STOP",
                          "TORSO_SURRENDER_START", "TORSO_SURRENDER_STOP"]
            if name in ("tusken", "noghri"):
                clips += ["BOTH_TUSKENATTACK1", "BOTH_TUSKENATTACK2", "BOTH_TUSKENATTACK3", "BOTH_TUSKENLUNGE1"]
            if name in ("boba_fett", "rockettrooper2", "rockettrooper2officer"):
                assert fields["force_jump_level"] == "3" and fields["nav_can_jump"] == "1"
                for sound in ("takeoff", "jet", "land"):
                    assert fields["snd_" + sound] == "duelist_" + sound
            if name == "boba_fett":
                assert fields["boba_undying"] == "1" and fields["snd_flame"] == "duelist_flame"
                assert all(fields["owns_" + key] == "1" for key in ("melee", "disruptor", "rocket_launcher", "blaster"))
            for clip in clips:
                path = re.search(rf'^anim {clip} "([^"]+)"', decl, re.M)[1]
                assert (game / path).is_file()
            mesh = re.search(r'^mesh (\S+)', decl, re.M)[1]
            assert (game / mesh).is_file()
            if name == "cultistcommando":
                joints = (game / mesh).read_text().split("mesh {", 1)[0]
                assert '"rhang_tag_bone"' in joints and '"lhang_tag_bone"' in joints
            if name in infantry:
                infantry_models[name] = mesh
            continue
        assert fields["spawnclass"] == "jkxJedi"
        for key in ("saber", "saber2"):
            if key in fields:
                assert fields[key] in sabers
        if "saber" in fields:
            assert int(fields["saberStylesKnown"]) & (1 << int(fields["saber_style"]))
        model = fields["model"].removesuffix("_model")
        decl = (defs / f"jk3_{model}.def").read_text()
        assert "anim ik_pose " in decl and "anim BOTH_FORCE_RAGE " in decl
        mesh = re.search(r'^mesh (\S+)', decl, re.M)[1]
        assert (game / mesh).is_file()
        for side in ("LEFT", "RIGHT"):
            for action in (f"FLIP_{side}", f"RUN_{side}", f"RUN_{side}_STOP", f"RUN_{side}_FLIP"):
                path = re.search(rf'^anim BOTH_WALL_{action} "([^"]+)"', decl, re.M)[1]
                assert (game / path).is_file(), (name, action)
        for clip in ("SABERPULL", "FORCEPUSH", "FORCEPULL", "RESISTPUSH", "FORCEGRIP_HOLD",
                     "FORCEGRIP_RELEASE", "FORCELIGHTNING", "FORCELIGHTNING_START",
                     "FORCELIGHTNING_HOLD", "FORCELIGHTNING_RELEASE", "PLAYER_PA_1", "PLAYER_PA_3",
                     "PLAYER_PA_3_FLY"):
            paths = re.findall(rf'^anim BOTH_{clip} "([^"]+)"', decl, re.M)
            assert len(paths) == 1 and (game / paths[0]).is_file(), (name, clip)
        if name == "kyle_boss":
            assert int(fields["spawnflags"]) & 1
            for clip in ("GRAB", "MISS", "PA_1", "PA_3"):
                assert f"anim BOTH_KYLE_{clip} " in decl
        models.add(mesh)
        for gait in ("walk", "run"):
            path = re.search(rf'^anim {gait} "([^"]+)"', decl, re.M)[1]
            speed = int(re.fullmatch(rf"models/jk3/duelist_{gait}_(\d+).md5anim", path)[1])
            animation = (game / path).read_text()
            fps = int(re.search(r"frameRate (\d+)", animation)[1])
            frames = re.findall(r"^frame \d+ \{\n([-\d.]+)", animation, re.M)
            assert len(frames) > 1 and '"origin" -1 1 0' in animation
            assert abs(float(frames[-1]) * fps / (len(frames) - 1) - speed) < 0.01, path
            if name == "cultist_destroyer":
                assert speed == (72 if gait == "walk" else 230)
        actors[name] = fields
    required = set(droids) | set(civilians) | set(pairs) | {"remote_bolt", "scepter_held"}
    assert required <= seen, required - seen
    assert infantry_models.keys() == infantry.keys(), infantry.keys() - infantry_models.keys()
    assert sight_ranges == {"boba_fett": 4096, "tuskensniper": 3000,
                            "rockettrooper2": 2048, "rockettrooper2officer": 2048}, sight_ranges
    assert infantry_models["tusken"] == infantry_models["tuskensniper"] != infantry_models["noghri"]
    # Deflection uses sndjedi. Outcast declarations share some speaker names.
    sounds = (game / "sound/jk3_duelists.sndshd").read_text()
    for role, speaker in (("reborn", "reborn1"), ("reborn_new", "reborn2"), ("alora", "alora"),
                          ("tavion", "tavion"), ("kyle", "kyle"), ("cultist_saber", "cultist1")):
        body = re.search(rf"entityDef academy_{role}\s*\{{([^}}]*)\}}", profiles)[1]
        cue = f"jk3/duelist/{speaker}/deflect"
        assert f'"snd_deflect" "{cue}"' in body, role
        banks = re.findall(rf"^{cue}\n\{{([^}}]*)\}}", sounds, re.M)
        assert len(banks) == 1, (role, cue)
        for number in range(1, 4):
            path = f"sound/jk3/chars/{speaker}/misc/deflect{number}.wav"
            assert path in banks[0] and (game / path).is_file(), (role, path)
    for speaker, count in (("tusken", 31), ("noghri1", 29), ("kothos", 50), ("rosh_boss", 52)):
        profile = (defs / f"jk3_{speaker}_voice.def").read_text()
        assert f"entityDef voice_{speaker}" in profile
        shaders = (game / f"sound/jk3_{speaker}.sndshd").read_text()
        paths = re.findall(r"^sound/jk3/[^\s]+\.wav$", shaders, re.M)
        # Animation frame shaders reuse the corresponding voice samples.
        # Require the exact aliases and keep the original bank unique.
        aliases = {"land1", "jump1"}
        if speaker != "tusken":
            aliases.add("choke1")
        frames = re.findall(rf"^jk3/npc/{speaker}/snd_jk3frame_0_(\w+)\n\{{([^}}]*)\}}", shaders, re.M)
        assert len(frames) == len(aliases) and {key for key, _ in frames} == aliases, speaker
        for key, body in frames:
            sample = f"sound/jk3/chars/{speaker}/misc/{key}.wav"
            assert re.findall(r"^sound/\S+", body, re.M) == [sample] and paths.count(sample) == 2, sample
        assert len(paths) - len(frames) == len(set(paths)) == count, (speaker, len(paths))
        assert all((game / path).stat().st_size > 44 for path in paths)
    assert infantry_models["gran"] == infantry_models["gran2"]
    assert len({infantry_models[name] for name in original_infantry}) == 7
    print(len(infantry_models), "Academy infantry profiles,", len(civilians), "civilians,", len(droids), "droids")
    assert {"rebornforceuser", "rebornfencer", "rebornacrobat", "shadowtrooper", "shadowtrooper2",
            "jedi2", "jedimaster", "jeditrainer"} <= actors.keys()
    legacy = ("rebornforceuser", "rebornfencer", "rebornacrobat")
    assert len({actors[name]["model"] for name in legacy}) == 1
    assert len(actors) == 53 and len(models) == 25, (len(actors), len(models))
    for name in ("rebornmaster", "rebornmasterdual", "rebornmasterstaff"):
        assert actors[name]["npc_class"] == "shadowtrooper" and actors[name]["health"] == "200"
    assert actors["rebornmaster"]["saber"] == "rebornmaster" and actors["rebornmaster"]["saberStylesKnown"] == "14"
    dual = actors["rebornmasterdual"]
    assert dual["saber"] == dual["saber2"] == "shadowtrooper" and dual["saber_style"] == "6"
    assert actors["rebornmasterstaff"]["saber"] == "dual_1" and actors["rebornmasterstaff"]["saber_style"] == "7"
    assert actors["rosh_dark"]["darkRosh"] == "1"
    for twin in ("dkothos", "vkothos"):
        assert actors[twin]["healRoshCount"] == "100" and actors[twin]["healRosh"] == "1"
        assert actors[twin]["no_ranged_fire"] == "1" and actors[twin]["saber_equipped"] == "0"
    assert actors["tavion_scepter"]["scepter"] == "1"
    for joint in ("flash", "weapon"):
        assert f'"{joint}_joint"' in profiles
    for bank in (sounds, (game / "sound/jk3_small_droids.sndshd").read_text()):
        samples = re.findall(r"^sound/\S+\.wav$", bank, re.M)
        assert samples and "duelist_droid_" in bank
        for sample in samples:
            assert re.fullmatch(r"sound/jk3/(?:chars|effects|movers|weapons)/[\w/-]+\.wav", sample), sample
            assert (game / sample).stat().st_size > 44, sample
    for shader in ("cloak", "decloak", "takeoff", "jet", "land", "change", "flame", "rage", "beam_loop"):
        block = re.search(rf"^duelist_{shader}\n\{{([^}}]*)\}}", sounds, re.M)
        assert block and len(re.findall(r"^sound/jk3/\S+\.wav$", block[1], re.M)) == 1, shader
    for cue in ("beam_warmup", "slam", "loop", "recharge", "slam_warmup"):
        assert (game / f"sound/jk3/weapons/scepter/{cue}.wav").stat().st_size > 44, cue
    assert all(f"anim BOTH_{anim} " in (defs / "jk3_duelist_tavion_new.def").read_text()
               for anim in ("SCEPTER_START", "SCEPTER_HOLD", "SCEPTER_STOP", "TAVION_SCEPTERGROUND"))
    assert actors["alora"]["npc_class"] == "reborn" and actors["alora_dual"]["npc_class"] == "alora"
    assert actors["reborn_dual"]["saber2"] == "reborn"
    assert actors["reborn_staff"]["saber_style"] == "7"
    assert actors["cultist_saber_all"]["saberStylesKnown"] == "14"
    assert actors["cultist_destroyer"]["npc_weapon"] == "wp_melee"
    print(len(actors), "Academy Jedi profiles,", len(models), "model and skin bindings")


def check_cuts(log, *, legacy_controls):
    katas = {"BOTH_A1_SPECIAL", "BOTH_A2_SPECIAL", "BOTH_A3_SPECIAL",
             "BOTH_A6_SABERPROTECT", "BOTH_A7_SOULCAL"}
    previous = {}
    counts = {"A": 0, "S": 0}
    for actor, clip, start, end, event in re.findall(
            r"SABER_BIND actor=(\S+) move=\d+ clip=(\S+) .*?start=(\d+) end=(\d+) event=(\w+)", log):
        old, deadline = previous.get(actor, ("", 0))
        if re.match(r"BOTH_[AS][1-7]_", old):
            counts[old[5]] += 1
            if int(start) < deadline:
                print(actor, old, "due", deadline, "replaced", start, "by", clip, event)
                # Academy PM_SaberMoveOkayForKata allows a legacy start
                # to become a kata. An active cut or kata cannot do this.
                start_kata = (legacy_controls and old.startswith("BOTH_S") and
                              event == "jump_attack" and clip in katas)
                assert event == "blade_contact" or start_kata, (actor, old, clip, event)
        previous[actor] = clip, int(end)
    assert counts["A"] and counts["S"]
    print("Binds with observed successors", counts)


def matchups():
    opponents = ("reborn_new", "reborn_dual", "reborn_staff")
    pairs = [(f"{style}_{i}", style) for i in range(2) for style in opponents]
    return opponents, pairs


def check_matrix(log):
    opponents, pairs = matchups()
    check_cuts(log, legacy_controls=True)
    actors = [(f"npc_{tag}", style) for tag, style in pairs] + [(f"target_{s}", s) for s in opponents]
    for actor, style in actors:
        rows = [line for line in log.splitlines() if f"actor={actor} " in line]
        moves = set(re.findall(r"torso=(BOTH_A\d_[A-Z_]+)", "\n".join(rows)))
        print(actor, "attacks", sorted(moves), "parries", sum(line.startswith("DUEL_PARRY ") for line in rows))
        assert any(line.startswith("DUEL_MOVE_STATE ") for line in rows), actor
        assert moves and any(re.match(r"SABER_BLADE_PASS .* power=[1-9]", line) for line in rows), actor
        if actor.startswith("target_"):
            assert any(f"actor={actor} target=player1 " in line for line in rows), actor
        if style != "reborn_new":
            index = 8 if style == "reborn_dual" else 1
            for event in ("JEDI_BLADE ", "SABER_BLADE_PASS "):
                assert any(line.startswith(event) and f"index={index} " in line for line in rows), actor
    assert re.search(r"SABER_POSE .*actor=player1 .*torso=BOTH_A\d_", log)


def exchange(q4, role, skill, reload, matrix, mixed, twins, pit=False):
    from jkx_academy_force import PROFILE, ROOT, RUNTIME, native_run

    name = f"academy-combat-{role}-{skill}"
    if matrix:
        name = f"academy-exchanges-{skill}"
    if mixed:
        name = f"academy-pit2-mixed-{skill}"
    if twins:
        name = f"academy-twins-{skill}"
    if pit:
        name += "-pit2"
    cfg = PROFILE / "jkx/configs" / (name + ".cfg")
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1",
                "com_skipLoadingContinue 1", "d_saberBattleLog 1", "ai_debugActions *",
                f"g_skill {skill}", "devmap jk3/yavin1b", "waitMsec 10000", "notarget",
                'spawn academy_luke name teacher team 0 origin "304 -4770 475" angle 270 neverDormant 1',
                f'spawn academy_{role} name pupil team 1 origin "304 -4910 475" angle 90 neverDormant 1',
                "waitMsec 19000" if role == "cultist_destroyer" else "waitMsec 9500", "quit"]
    if not mixed and not matrix and not twins:
        commands[-4:-4] = ["god", "noclip", "setviewpos 363 -4660 678 0 0 0"]
        if role == "kyle_boss":
            # Multiple independent close starts. Leave the retail 1-in-31 choice untouched.
            commands = commands[:-4]
            for trial in range(5):
                commands += ['spawn academy_luke name teacher team 0 origin "304 -4800 475" angle 270 neverDormant 1',
                             'spawn academy_kyle_boss name pupil team 1 origin "304 -4860 475" angle 90 neverDormant 1',
                             "waitMsec 10000", "remove pupil", "remove teacher", "waitMsec 600"]
            commands.append("quit")
        if reload:
            commands[-2:-1] = ["waitMsec 1350", "saveGame jedi_rage", "wait 15", "loadGame jedi_rage", "waitMsec 5400"]
    if matrix:
        commands = commands[:-4] + ["god", "noclip", "setviewpos 363 -4660 678 0 0 0"]
        commands.append("g_saberNewControlScheme 0")
        opponents, pairs = matchups()
        # setviewpos takes eye height. The old uphill start put the hull
        # inside a brush, leaving the player sliding away before combat.
        player = "780 -1092 40 0 0 0" if pit else "132 -4653 340 0 90 0"
        left, right = ("780 -1092 -10", "852 -1092 -10") if pit else ("132 -4653 276", "132 -4581 276")
        yaw = 0 if pit else 90
        for tag, style in pairs:
            commands += [f'spawn academy_luke name teacher_{tag} team 0 origin "{left}" angle {yaw} neverDormant 1',
                         f'spawn academy_{style} name npc_{tag} team 1 origin "{right}" angle {yaw + 180} neverDormant 1',
                         "waitMsec 10000", f"remove npc_{tag}", f"remove teacher_{tag}", "waitMsec 600"]
        commands += [f"setviewpos {player}", "noclip", "notarget", "give all", "pm_thirdPerson 1",
                     "testWeaponScope weapon_saber", "waitMsec 1500"]
        for style in opponents:
            commands += [f"setviewpos {player}", "waitMsec 800", "testMission player1",
                         "waitMsec 500", "testMission player1",
                         f'spawn academy_{style} name target_{style} team 1 origin "{right}" angle {yaw + 180} neverDormant 1',
                         "waitMsec 3000", f"openq4_testInput 1850 attack aim target_{style} joint thoracic",
                         # A lock can replace the opening attack. Allow the paired
                         # release and recovery to finish before checking for another cut.
                         "waitMsec 12000", "openq4_testInput 0", f"remove target_{style}", "waitMsec 650"]
        commands += ["quit"]
    if mixed:
        commands = commands[:6] + [f"g_skill {skill}", "devmap jk2/pit2", "waitMsec 1600", "notarget", "noclip",
                                   "setviewpos 806 -1370 4 0 90 0",
                                   'spawn academy_luke name teacher team 0 origin "795 -1092 -10" angle 0 neverDormant 1',
                                   "waitMsec 10000", "quit"]
    if twins:
        maximum = 240 if reload else 60
        commands = commands[:10] + [
            "god", "noclip", "setviewpos 363 -4660 678 0 0 0",
            f'spawn academy_rosh_dark name dark team 1 origin "304 -4800 475" angle 270 neverDormant 1 map_health {maximum}',
            'spawn academy_dkothos name dk team 1 origin "304 -4860 475" angle 90 neverDormant 1',
            'spawn academy_vkothos name vk team 1 origin "304 -4730 475" angle 270 neverDormant 1',
            "waitMsec 1000", "damage dark 1000 damage_tower_crush"]
        if reload:
            commands += ["waitMsec 1600", "saveGame jedi_twins", "wait 15", "loadGame jedi_twins"]
        commands += ["waitMsec 8000", "remove dk", "remove vk", "wait 10",
                     "damage dark 1000 damage_tower_crush", "wait 3", "testMission dark", "waitMsec 1500", "quit"]
    if pit:
        # Keep the Yavin slope case available independently. Pit2's lower
        # platform gives adjacent starts for measuring attacks and saves.
        commands[7:10] = ["devmap jk2/pit2", "waitMsec 500", "remove tavion", "waitMsec 600", "notarget"]
        positions = {"363 -4660 678": "806 -1370 80", "304 -4770 475": "820 -1056 -10",
                     "304 -4910 475": "820 -1128 -10",
                     "304 -4800 475": "820 -1062 -10",
                     "304 -4860 475": "820 -1122 -10"}
        for start, destination in positions.items():
            commands = [cmd.replace(start, destination) for cmd in commands]
        if reload:
            commands[commands.index("waitMsec 1350")] = "waitMsec 650"
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands) + "\n")
    try:
        (PROFILE / (name + "-process.log")).unlink(missing_ok=True)
        launch = ["+set", "in_mouse", "0", "+set", "in_joystick", "0"]
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", name, launch + ["+exec", "configs/" + cfg.name],
                         600 if matrix else 180, visible=True, render_api="vulkan")
    finally:
        cfg.unlink(missing_ok=True)
    if twins:
        assert "unknown NPC voice profile 'kothos'" not in log
        assert "unknown NPC voice profile 'rosh_boss'" not in log
        if reload:
            prefix, suffix = re.split(r"loading a v\d+ savegame", log)
            prefix = prefix.split("Saved 'jedi_twins'")[0]
            assert re.findall(r"JEDI_TWIN_RESTORE actor=dark frame=(\d+) channels=(\d+)", suffix) == [("19", "2")]
            assert "JEDI_TWIN " in prefix and "JEDI_TWIN " in suffix
            log = prefix + suffix
        assert log.count("actor=dark clip=BOTH_FORCEHEAL_STOP") == 1
        pulses = re.findall(r"JEDI_TWIN .*actor=(dk|vk) partner=dark health=(\d+)->(\d+)", log)
        assert {row[0] for row in pulses} == {"dk", "vk"}, pulses
        health = 1
        for actor, before, after in pulses:
            assert int(before) == health and min(maximum, health + 1 + 2 * skill) <= int(after) <= min(maximum, health + 4 + 3 * skill)
            health = int(after)
        assert health == maximum
        assert int(re.search(r"testMission: name=dark health=(-?\d+)", log)[1]) <= 0
        print("Kothos pulses", len(pulses), "final health", health)
        return
    if mixed:
        for actor, target in (("tavion", "teacher"), ("teacher", "tavion")):
            assert f"actor={actor} target={target} " in log
            print(actor, sorted(set(re.findall(rf"DUEL_DECIDE .*actor={actor} .*style=(\d+)", log))))
        assert "JEDI_OPENING_STYLE actor=teacher" in log
        return
    if matrix:
        positions = re.findall(r"testMission: name=player1 .* origin=\(([^)]+)\)", log)
        support = re.findall(r"testMissionJump: .* walkable=(\d+)", log)
        assert len(positions) == 2 * len(opponents) and support == ["1"] * len(positions), support
        x, y = map(float, player.split()[:2])
        for before, after in zip(positions[::2], positions[1::2]):
            a, b, _ = map(float, before.split())
            assert before == after and abs(a - x) < 1 and abs(b - y) < 1, (before, after)
        check_matrix(log)
        return
    assert "JEDI_OPENING_STYLE actor=teacher" in log and "JEDI_OPENING_STYLE actor=pupil" in log
    if role == "kyle_boss":
        assert log.count("JEDI_OPENING_STYLE actor=pupil") == 5
        choices = re.findall(r"JEDI_SPECIAL .*actor=pupil clip=BOTH_KYLE_(GRAB|MISS)", log)
        pairs = re.findall(r"JEDI_GRAB .*clips=BOTH_KYLE_PA_([13]),BOTH_PLAYER_PA_([13])", log)
        assert all(attacker == victim for attacker, victim in pairs)
        print(name, "requests", choices, "pairs", pairs)
    if role in {"reborn_dual", "alora_dual", "reborn_staff"}:
        style, index = (7, 1) if role == "reborn_staff" else (6, 8)
        assert f"actor=pupil style={style} index={index} " in log, name
    if role == "cultist_destroyer":
        commits = re.findall(r"JEDI_DESTROYER t=(\d+) actor=pupil commit distance=(-?[\d.]+) end=(\d+)", log)
        blasts = re.findall(r"JEDI_DESTROYER t=(\d+) actor=pupil explode health=(\d+)->(-?\d+)", log)
        positions = re.findall(r"DUEL_MOVE_STATE t=\d+ actor=pupil pos=\S+ (\S+)", log)
        assert any(float(y) > -4880 for y in positions), "run clip did not advance"
        if reload:
            assert re.search(r"actor=pupil commit .*Saved 'jedi_rage'.*loading a v\d+ savegame.*actor=pupil explode", log, re.S)
        print(name, commits, blasts)
        assert len(commits) == len(blasts) == 1
        assert int(commits[0][0]) < int(commits[0][2]) <= int(blasts[0][0])
        assert float(commits[0][1]) < 33 and int(blasts[0][1]) > int(blasts[0][2])
    print(name, "spawned", re.findall(r"JEDI_OPENING_STYLE actor=pupil.*", log))


if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser()
    parser.add_argument("--q4", type=Path)
    parser.add_argument("--role", choices=("reborn_new", "reborn_dual", "reborn_staff", "alora_dual",
                                          "kyle_boss", "tavion_scepter", "tavion_sith_sword", "cultist_destroyer"), default="reborn_new")
    parser.add_argument("--skill", type=int, choices=range(3), default=1)
    parser.add_argument("--reload", action="store_true", help="restore during twin healing or Destroyer commitment")
    parser.add_argument("--matrix", action="store_true", help="two Jedi opponents and one player trial per style")
    parser.add_argument("--pit", action="store_true", help="Run the same attack trials on the Pit2 lower platform")
    parser.add_argument("--twins", action="store_true")
    parser.add_argument("--mixed", action="store_true", help="Academy Luke against Outcast Tavion on Pit2")
    args = parser.parse_args()
    if args.pit and (args.mixed or args.twins):
        parser.error("--pit selects a combat fixture only")
    if args.twins and (args.mixed or args.matrix or args.role != "reborn_new"):
        parser.error("--twins selects its own actors")
    if args.mixed and (args.matrix or args.reload or args.role != "reborn_new"):
        parser.error("--mixed selects its own actors")
    if args.matrix and (args.reload or args.role != "reborn_new"):
        parser.error("--matrix selects its own actors")
    if args.reload and not args.twins and args.role != "cultist_destroyer":
        parser.error("--reload requires --twins or --role cultist_destroyer")
    roster()
    if args.q4:
        exchange(args.q4, args.role, args.skill, args.reload, args.matrix, args.mixed, args.twins, args.pit)
