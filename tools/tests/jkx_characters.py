# Copyright (C) 2026 JKX
"""Verify installed Academy character declarations and opt-in live family swaps."""
import argparse
from collections import Counter
from pathlib import Path
import re
import sys
import zipfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run

FAMILIES = {"tf": (8, 7, 5), "hm": (5, 8, 5), "hf": (3, 7, 5),
            "kdm": (3, 7, 5), "rm": (3, 7, 5), "zf": (3, 7, 5)}


def check_retail_frames(archive):
    """Compare every base humanoid event, including multiple cues on the same frame."""
    with zipfile.ZipFile(archive) as assets:
        source = assets.read("models/players/_humanoid/animevents.cfg").decode("latin1")
    expected = Counter()
    for line in source.splitlines():
        fields = line.partition("//")[0].upper().split()
        if len(fields) >= 3 and fields[1].startswith("AEV_"):
            # Raven stores zero-based offsets. Native frame commands start at one.
            expected[fields[0], int(fields[2]) + 1, fields[1]] += 1
    assert expected.total() == 519, expected.total()
    for family in FAMILIES:
        role = f"jedi_{family}"
        definition = (ROOT / f".install/jkx/def/jk3_character_{role}.def").read_text()
        body = re.search(rf"^model {role}_model\s*\{{(.*?)(?=^(?:model|entityDef) |\Z)", definition, re.S | re.M)
        assert body, role
        actual = Counter()
        for clip, commands in re.findall(r'^anim (\w+) "[^"]+"\n\{\n([^}]+)\}', body[1], re.M):
            if not clip.isupper():
                continue  # Native movement aliases have separate coverage.
            for frame, command in re.findall(r"^frame (\d+) (.+)$", commands, re.M):
                if command.startswith("sound_"):
                    kind = "AEV_SOUNDCHAN"
                elif command in ("leftfoot", "rightfoot", "event heavyLeftFoot", "event heavyRightFoot"):
                    kind = "AEV_FOOTSTEP"
                else:
                    assert command in ("event jkxPushBlur", "event jkxBladeClash"), command
                    kind = "AEV_EFFECT"
                actual[clip, int(frame), kind] += 1
        assert actual == expected, (role, expected - actual, actual - expected)
    print(f"{expected.total()} retail clip/frame/event bindings matched on {len(FAMILIES)} player rigs")


def check_walk_rig(rig, definition, actor):
    parents = {name: rig[int(index)][0] if int(index) >= 0 else None for name, index in rig}
    keys = dict(re.findall(r'^"ik_(\w+)" "([^"]+)"', definition, re.M))
    assert keys["numLegs"] == "2" and keys["hip1"] != keys["hip2"], actor
    for leg in ("1", "2"):
        parent = keys["waist"]
        for joint in ("hip", "knee", "ankle", "foot"):
            child = keys[joint + leg]
            if joint == "foot" and child == parent:
                # The Academy humanoid terminates at the talus.
                continue
            ancestor = parents[child]
            while ancestor and ancestor != parent:
                ancestor = parents[ancestor]
            assert ancestor == parent, (actor, child, parent)
            parent = child


def check_steps(body, role):
    cues = {}
    for name, commands in re.findall(r'^anim (\w+) "[^"]+"\n\{\n([^}]+)\}', body, re.M):
        steps = [(int(frame), side) for frame, side in re.findall(
            r"^frame (\d+) (leftfoot|rightfoot|event heavy(?:Left|Right)Foot)$", commands, re.M)]
        if steps:
            assert name not in cues, (role, name)
            cues[name] = steps
    # 74 authored clips plus the walk/run aliases, including one-shot final contacts.
    assert len(cues) == 76 and sum(map(len, cues.values())) == 185 + 4, role
    for clip, frame in (("BOTH_PULL_IMPALE_SWING", 31), ("BOTH_GETUP_FROLL_F", 27),
                        ("BOTH_GETUP_BROLL_L", 26), ("BOTH_GETUP_BROLL_R", 26), ("BOTH_KYLE_MISS", 14)):
        assert cues[clip][-1][0] == frame, (role, clip, cues[clip])
    left, right = "leftfoot", "rightfoot"
    heavy_left, heavy_right = "event heavyLeftFoot", "event heavyRightFoot"
    assert cues["walk"] == cues["BOTH_WALK1"] == [(7, right), (21, left)], role
    assert cues["BOTH_WALK2"] == [(6, right), (19, left)], role
    for name in ("run", "BOTH_RUN1", "BOTH_RUN2", "BOTH_RUN_DUAL"):
        assert cues[name] == [(9, heavy_right), (21, heavy_left)], (role, name)
    assert cues["BOTH_RUN_STAFF"] == [(4, heavy_right), (11, heavy_left)], role
    assert cues["BOTH_WALL_RUN_LEFT"] == [(11, left), (18, right), (27, left)], role
    assert cues["BOTH_WALL_RUN_RIGHT"] == [(10, right), (18, left), (26, right)], role
    assert cues["BOTH_FORCEWALLRUNFLIP_START"] == [
        (2, left), (8, right), (12, left), (18, right), (24, left)], role


def check_animation_sounds(body, role, bank):
    gestures = {"BOTH_ENGAGETAUNT", "BOTH_GESTURE1", "BOTH_DUAL_TAUNT", "BOTH_STAFF_TAUNT",
                "BOTH_BOW", "BOTH_MEDITATE", "BOTH_MEDITATE_END"}
    gestures.update(f"BOTH_{action}_{style}" for action in ("SHOWOFF", "VICTORY")
                    for style in ("FAST", "MEDIUM", "STRONG", "DUAL", "STAFF"))
    bindings = re.findall(r"^anim (\w+) ", body, re.M)
    assert all(bindings.count(clip) == 1 for clip in gestures), (role, gestures - set(bindings))
    pulses = [(clip, int(frame)) for clip, commands in re.findall(
        r'^anim (\w+) "[^"]+"\n\{\n([^}]+)\}', body, re.M)
        for frame in re.findall(r"^frame (\d+) event jkxPushBlur$", commands, re.M)]
    assert sorted(pulses) == [("BOTH_VICTORY_STAFF", n) for n in range(84, 95)] + [
        ("BOTH_VICTORY_STRONG", n) for n in range(66, 69)], (role, pulses)
    clashes = [(clip, int(frame)) for clip, commands in re.findall(
        r'^anim (\w+) "[^"]+"\n\{\n([^}]+)\}', body, re.M)
        for frame in re.findall(r"^frame (\d+) event jkxBladeClash$", commands, re.M)]
    assert sorted(clashes) == [("BOTH_SHOWOFF_DUAL", n) for n in (7, 9, 11, 13)] + [
        ("BOTH_VICTORY_DUAL", n) for n in range(16, 20)], (role, clashes)
    voices = {}
    weapons = []
    saber = []
    for clip, commands in re.findall(r'^anim (\w+) "[^"]+"\n\{\n([^}]+)\}', body, re.M):
        for frame, part, shader in re.findall(
                r"^frame (\d+) sound_(upper_weapon|upper|lower) jk3/anim/(\S+)$", commands, re.M):
            assert shader in bank, (role, clip, shader)
            if shader.startswith("weapons/saber/") and not shader.endswith("/saberhitwall1"):
                saber.append((clip, int(frame), part, shader.split("/")[-1]))
            elif part == "upper_weapon":
                weapons.append((clip, int(frame), shader))
        voiced = re.findall(r"^frame (\d+) sound_(upper|lower) snd_jk3frame_(\d+)_(\w+)$", commands, re.M)
        if voiced:
            assert clip not in voices, (role, clip)
            voices[clip] = [(int(frame), part, int(chance), name) for frame, part, chance, name in voiced]
    impact = "weapons/saber/saberhitwall1"
    assert impact in bank and sorted(weapons) == [
        ("BOTH_VICTORY_STAFF", 32, impact), ("BOTH_VICTORY_STRONG", 15, impact)], (role, weapons)
    assert len(set(saber)) == len(saber) == 184, role
    assert sum(part == "upper_weapon" for _, _, part, _ in saber) == 11, role
    assert [cue for cue in saber if cue[2] == "lower"] == [
        ("BOTH_A7_SOULCAL", 17, "lower", "saberhup_7_9")], role
    for sample, count in (("saberhup_1_3", 88), ("saberhup_4_6", 44), ("saberhup_7_9", 13),
                          ("saberspin", 15), ("saberspinoff", 10), ("saberspin1", 1),
                          ("saberspin2", 4), ("saber_catch", 9)):
        assert sum(name == sample for _, _, _, name in saber) == count, (role, sample)
    assert ("BOTH_B6__R___", 2, "upper", "saberhup_1_3") in saber, role
    assert ("BOTH_VICTORY_STAFF", 15, "upper_weapon", "saberspin") in saber, role
    assert ("BOTH_A3_SPECIAL", 29, "upper", "saberhup_7_9") in saber, role
    assert sorted(frame for clip, frame, _, name in saber
                  if clip == "BOTH_A6_SABERPROTECT" and name == "saber_catch") == [70, 71], role
    assert sum(map(len, voices.values())) == 45, role
    assert sum(part == "lower" for events in voices.values() for _, part, _, _ in events) == 4, role
    assert voices["BOTH_KYLE_MISS"] == [(2, "upper", 0, "land1")], role
    assert (86, "upper", 0, "pain75") in voices["BOTH_PLAYER_PA_1"], role
    assert (87, "lower", 0, "choke1") in voices["BOTH_PLAYER_PA_2"], role
    assert (6, "lower", 0, "jump1") in voices["BOTH_KYLE_PA_3"], role
    assert (36, "upper", 0, "choke") in voices["BOTH_PLAYER_PA_3"], role
    assert voices["BOTH_RIGHTHANDCHOPPEDOFF"] == [
        (frame, "upper", chance, "death") for frame, chance in ((26, 30), (65, 0), (89, 30), (101, 30))], role
    cues = {}
    for clip, commands in re.findall(r'^anim (\w+) "[^"]+"\n\{\n([^}]+)\}', body, re.M):
        events = [(int(frame), part, shader) for frame, part, shader in re.findall(
            r"^frame (\d+) sound_(upper|lower) jk3/anim/(\S+)$", commands, re.M)]
        if events:
            assert clip not in cues, (role, clip)
            assert all(shader in bank for _, _, shader in events), (role, clip, events)
            cues[clip] = events
    generic = [part for clip, events in cues.items() if not clip.startswith("BOTH_CIN_")
               for _, part, shader in events if not shader.startswith("weapons/saber/")]
    trooper = role == "y1b_trooper_model"
    reborn = role == "duelist_reborn_new_model"
    for i, frame in enumerate((7, 7, 5), 1):
        clip = f"BOTH_TUSKENATTACK{i}"
        assert bindings.count(clip) == 1 and cues[clip] == [
            (frame, "upper", "weapons/tusken_staff/swing")], (role, clip)
    lunge = re.findall(r'^anim BOTH_TUSKENLUNGE1 "[^"]+"\n\{\n([^}]+)\}', body, re.M)
    assert len(lunge) == 1 and lunge[0].splitlines()[:2] == ["frame 6 leftfoot", "frame 10 rightfoot"], role
    assert "BOTH_TUSKENLUNGE1" not in cues and "sound_" not in lunge[0], role
    assert generic.count("upper") == 19 + int(reborn), (role, generic.count("upper"))
    assert generic.count("lower") == 63 + (42 if trooper else 0), (role, generic.count("lower"))
    bodyfall = "player/bodyfall_human"
    impact = "chars/stormtrooper/bodyfall_trooper"
    first = [(14, "lower", bodyfall)]
    if trooper:
        first.append((14, "lower", impact))
    assert cues["death"] == cues["BOTH_DEATH1"] == first, role
    if trooper:
        clank = "chars/stormtrooper/clank1"
        deaths = [event for i in range(1, 26) for event in cues[f"BOTH_DEATH{i}"]]
        assert len(deaths) == 70 and sum(shader == impact for _, _, shader in deaths) == 29
        # idAnim groups commands by frame. Both impacts play in authored order.
        assert sorted(cues["BOTH_DEATH13"], key=lambda event: event[0]) == [
            (13, "lower", clank), (18, "lower", clank), (34, "lower", bodyfall), (34, "lower", impact),
            (50, "lower", clank), (51, "lower", clank)]
    if reborn:
        assert [event for event in cues["BOTH_GESTURE1"] if event[2].startswith("chars/")] == [
            (38, "upper", "chars/reborn1/misc/victory1")]
    assert ("frame 7 sound_upper jk3/npc/tusken/anger" in body) == (role == "duelist_tusken_model"), role
    assert cues["BOTH_MELEE1"] == [(3, "upper", "weapons/melee/swing")], role
    assert cues["BOTH_KYLE_PA_2"] == [(1, "upper", "movers/objects/objecthit"),
                                      (50, "upper", "weapons/force/pull"),
                                      (86, "upper", "weapons/force/push"),
                                      (33, "lower", "weapons/melee/punch")], role
    cinema = {clip: events for clip, events in cues.items() if clip.startswith("BOTH_CIN_")}
    if "models/jk3/cin_both_cin_5.md5anim" in body:
        assert sum(map(len, cinema.values())) == 17, role
        assert cinema["BOTH_CIN_5"][0] == (47, "lower", "player/footsteps/stone_step1"), role
        assert cinema["BOTH_CIN_5"][-1] == (309, "lower", "weapons/force/jump"), role
        assert cinema["BOTH_CIN_10"] == [(635, "lower", "effects/cloth3")], role
        assert cinema["BOTH_CIN_11"][-1] == (616, "lower", "effects/cloth3"), role
    else:
        assert not cinema, (role, cinema)


def check_frame_voice(game, speaker):
    profile = (game / f"def/jk3_{speaker}_voice.def").read_text()
    bank = (game / f"sound/jk3_{speaker}.sndshd").read_text()
    def samples(cue):
        key = re.search(rf'^"snd_jk3frame_{cue}" "([^"]+)"$', profile, re.M)
        assert key and key[1].startswith(f"jk3/npc/{speaker}/"), (speaker, cue)
        shader = re.search(rf"^{re.escape(key[1])}\n\{{([^}}]+)\}}", bank, re.M)
        assert shader, (speaker, cue)
        paths = re.findall(r"^sound/\S+\.wav$", shader[1], re.M)
        assert paths and all((game / path).is_file() for path in paths), (speaker, cue)
        return sorted(paths)
    for name in ("choke1", "land1", "jump1", "pain25", "pain50", "pain75", "pain100"):
        assert samples(f"0_{name}") == [f"sound/jk3/chars/{speaker}/misc/{name}.wav"]
    for name in ("choke", "pushed", "death") + (("taunt", "gloat", "combat") if speaker.startswith("kyle") else ()):
        assert samples(f"0_{name}") == [f"sound/jk3/chars/{speaker}/misc/{name}{i}.wav" for i in range(1, 4)]
    assert samples("30_death") == samples("0_death")
    assert '"snd_jk3frame_0_gasp"' not in profile, speaker


def check_player_faces(game: Path) -> None:
    """Check actual library paths, channel ownership and MP inheritance independently."""
    expected = {"FACE_ALERT", "FACE_DEAD", "FACE_FROWN", "FACE_SMILE", *(f"FACE_TALK{i}" for i in range(1, 5))}
    masks = ["torso ( *lower_lumbar *Motion -*face )", "legs ( *origin -*lower_lumbar -*Motion -*face )",
             "head ( *face )"]

    def validate(role, body, title, child=False):
        assert re.findall(r"^channel (.+)$", body, re.M) == masks, role
        mesh = re.search(rf"^mesh (models/{title}/\S+\.md5mesh)$", body, re.M)
        assert mesh, role
        path = game / mesh[1]
        with path.open() as source:
            joints = re.findall(r'^"(\w+)" (-?\d+) \(', source.read(12000), re.M)
        assert {"face", "jaw"} <= dict(joints).keys(), role
        library = path.with_suffix(".q3anims").read_text().strip().strip('"')
        names = re.findall(r'^anim (FACE_\w+) "?([^"\s]+)', body, re.M)
        if child:
            assert not names and re.findall(r"^inherit (\S+)$", body, re.M) == ["jaden_model"], role
            assert library == jaden, role
            return
        # LoadAnimationLibrary publishes the whole table after explicit model
        # declarations. No duplicate bindings should move saved clip indices.
        bank = (game / library).read_text()
        prefixes = ["LEFTUP", "RIGHTUP"]
        for stance in ([1, 3, 4, 6, 7] if title == "jk3" else [1, 3]):
            prefixes.extend((f"S{stance}_LUP", f"S{stance}_RUP"))
        expected_slopes = {f"LEGS_{prefix}{level}" for prefix in prefixes for level in range(1, 6)}
        slopes = re.findall(r'^clip "(LEGS_\w+UP[1-5])" "([^"]+)" \d+ 2 -1 \d+$', bank, re.M)
        assert len(slopes) == len(expected_slopes) and set(dict(slopes)) == expected_slopes, role
        assert all((game / path).is_file() for _, path in slopes), role
        clips = dict(re.findall(r'^clip "(FACE_\w+)" "([^"]+)"', bank, re.M))
        assert set(clips) == (expected | {"FACE_TALK0"} if title == "jk3" else expected), role
        assert len(names) == len(clips) and dict(names) == clips, role
        for clip in clips.values():
            with (game / clip).open() as source:
                hierarchy = source.read(8000).split("hierarchy {", 1)[1].split("}", 1)[0]
                assert re.findall(r'^"(\w+)" (-?\d+) ', hierarchy, re.M) == joints, (role, clip)
        return library

    def model(filename, role, title):
        text = (game / "def" / filename).read_text()
        body = re.search(rf"^model {role}\s*\{{(.*?)(?=^(?:model|entityDef) |\Z)", text, re.S | re.M)
        assert body, role
        return validate(role, body[1], title)

    if (game / "def/kyle_presentation.def").exists():
        model("kyle_presentation.def", "kyle_gameplay_model", "jk2")
    jaden = model("jk3_jaden.def", "jaden_model", "jk3")
    for family in FAMILIES:
        stem = f"jedi_{family}"
        model(f"jk3_character_{stem}.def", stem + "_model", "jk3")
    if (game / "def/jk3mp_models.def").exists():
        models = set()
        for stem, count in (("models", 41), ("team_models", 82), ("players", 15)):
            body = (game / f"def/jk3mp_{stem}.def").read_text()
            roles = re.findall(r"^model (mp3bot_\w+_model)\s*\{([^}]*)\}", body, re.M)
            if stem == "players":
                # H24 appends class-only bodies independently of the selectable roster.
                siege = re.search(r"^entityDef jk3mp_siege_appearances\s*\{([^}]*)\}", body, re.M)
                assert siege, stem
                classes = set(re.findall(r'"(mp3bot_\w+_model)"', siege[1]))
                assert len(classes) == 8 and classes <= {name for name, _ in roles}, classes
                count += len(classes)
            assert len(roles) == count, stem
            for role, definition in roles:
                assert role not in models, role
                models.add(role)
                validate(role, definition, "jk3", child=True)


def check_effect_curves(game):
    effects = game / "effects/jk3"
    fire = (effects / "fire_wall.fx").read_text()
    # The flame and smoke have independent count/delay rules. A shader
    # list belongs to a birth, never to three separate smaller bursts.
    _, flame_stage, smoke = fire.split('spawner "')
    assert flame_stage.startswith("fire_wall_0_0\" { ravenBurst start 0,0 duration 0.2,0.2 ravenAcademyCount count 14,18")
    assert 'material "jk3/env/fire2"' in flame_stage
    assert re.findall(r'ravenMaterial "([^"]+)"', flame_stage) == ["jk3/env/fire3", "jk3/env/fire4"]
    assert "ravenGravity 0,120" in flame_stage and "ravenRotationDelta -5 5 0" in flame_stage
    assert "size { line 3,3,6,6 }" in flame_stage and "ravenPairedTint" in flame_stage
    assert smoke.startswith("fire_wall_1_0\" { ravenEvenBurst start 0,0 duration 0.2,0.2 ravenAcademyCount count 4,5")
    assert "ravenGravity 40,100" in smoke and "acceleration { box 0,-10,-10,0,10,10 }" in smoke
    assert "ravenAlphaCurve 3 50 50" in fire and "ravenSizeCurve 5 50 50" in fire
    mist = (effects / "waterfall_mist.fx").read_text()
    assert "ravenAlphaCurve 8 1 1" in mist and "ravenSizeCurve 5 50 50" in mist
    flame = (effects / "boba/fthrw.fx").read_text()
    for curve in ("ravenSizeCurve 8 0 1", "ravenAlphaCurve 3 60 75", "ravenRGBCurve 2 35 45", "ravenPairedTint"):
        assert flame.count(curve) == flame.count("sprite {") > 0
    # The clamped smoke stage is a tail, independent of the sprite stages.
    jet = (effects / "boba/jetsp.fx").read_text()
    smoke = next(stage for stage in jet.split("spawner ") if "ravenRGBCurve 4 20 20" in stage)
    assert "line { duration" in smoke and "ravenPairedTint" in smoke


def check_character_choices(family, definition, parts):
    """The menu omits iconless variants that explicit playerModel can still use."""
    appearance = re.search(rf"entityDef appearance_jedi_{family}\s*\{{([^}}]*)\}}", definition)
    assert appearance, family
    fields = dict(re.findall(r'"([^"]+)"\s+"([^"]+)"', appearance[1]))
    heads = ("a1", "a2", "a3", "a4", "b1", "b2", "b3", "b4") if family == "tf" else ("a1", "b1", "c1")
    torsos = ("a1", "b1", "c1", "d1") + (("d2",) if family == "hm" else ()) + ("e1", "f1")
    for group, variants, available in zip(("head", "torso", "lower"), (heads, torsos, ("a1", "b1", "c1", "d1")),
                                         zip(*parts), strict=True):
        expected = [f"{group}_{part}" for part in variants]
        assert [fields[f"{group}_{i}"] for i in range(len(expected))] == expected, family
        assert f"{group}_{len(expected)}" not in fields and set(expected) <= set(available), family
    colors = 6 if family == "tf" else 9
    assert fields["tint_0"] == ("255 235 100" if family == "tf" else "255 255 255")
    assert f"tint_{colors}" not in fields
    for index in range(colors):
        rgb = fields[f"tint_{index}"].split()
        assert len(rgb) == 3 and all(0 <= int(channel) <= 255 for channel in rgb), family


def inventory():
    game = RUNTIME / "jkx"
    check_player_faces(game)
    for speaker in ("jaden_male", "jaden_fmle"):
        check_frame_voice(game, speaker)
    kyle = game / "def/kyle_presentation.def"
    if kyle.is_file():
        with (game / "models/jk2/kyle_gameplay.md5mesh").open() as source:
            rig = re.findall(r'^"(\w+)" (-?\d+) \(', source.read(12000), re.M)
        check_walk_rig(rig, kyle.read_text(), "kyle")
    check_effect_curves(game)
    burst = (game / "effects/jk3/force/pushblur.fx").read_text()
    assert re.findall(r'spawner "pushblur_0_\d" \{ start ([\d.]+),\1 count 1,1', burst) == [
        "0", "0.016", "0.033"]
    assert burst.count('duration 0.3,0.3 blend add material "jk3/env/forcePush"') == 3
    materials = (game / "materials/jk3/env.mtr").read_text()
    push = re.findall(r"^jk3/env/forcePush\n\{\n[^{}]*\{([^{}]*)\}\s*\}", materials, re.M)
    texture = "textures/jk3/gfx/effects/force_push.jpg"
    assert len(push) == 1 and re.findall(r"^map (\S+)$", push[0], re.M) == [texture]
    assert (game / texture).is_file(), texture
    blade = (game / "def/jk3_blade_clash.def").read_text()
    params = dict(re.findall(r'^"(\w+)" "([^"]+)"$', blade, re.M))
    assert {key: tuple(map(float, value.split())) for key, value in params.items()} == {
        "offset": (0, -20, 0), "radius": (6,), "height": (10,), "radial": (5, 8),
        "tail": (5, 8), "puff": (1, 2), "smoke": (4, 5), "runners": (1, 2), "delay": (0, 100)}
    layers = {name: (game / f"effects/jk3/saber/clash_{name}.fx").read_text()
              for name in ("radial", "tail", "puff", "smoke", "sound")}
    for layer in ("radial", "tail"):
        assert 'generatedLine blend add material "jk3/env/spark"' in layers[layer]
    assert "gravity 350,450" in layers["tail"]
    assert "fade { envelope jk3_saber_clash_alpha }" in layers["radial"]
    assert "ravenBurst start 0,0 duration 0.12,0.12 ravenAcademyCount count 1,1" in layers["smoke"]
    assert "gravity -32,-12" in layers["smoke"]
    assert "velocity { box 15,-12,-12,20,12,12 }" in layers["smoke"]
    assert 'ravenBurst soundShader "jk3/saber/clash"' in layers["sound"]
    clash_bank = (game / "sound/jk3_clash.sndshd").read_text()
    assert "minDistance 256\nmaxDistance 1506" in clash_bank
    for i in range(1, 4):
        sample = f"sound/jk3/weapons/saber/saberhitwall{i}.wav"
        assert sample in clash_bank and (game / sample).stat().st_size > 44
    shaders = (game / "sound/jk3_steps.sndshd").read_text()
    for cue in ("stone_step", "stone_run", "metal_step", "metal_run", "wood_walk", "wood_run",
                "rug_step", "rug_run", "water_walk", "water_run", "water_wade_0"):
        assert f"jk3/steps/{cue}\n" in shaders
        for variant in range(1, 5):
            sample = f"sound/jk3/player/footsteps/{cue}{variant}.wav"
            assert sample in shaders and (game / sample).stat().st_size > 44, sample
    bank = (game / "sound/jk3_anim.sndshd").read_text()
    shaders = re.findall(r"^jk3/anim/(\S+)$", bank, re.M)
    assert len(shaders) == len(set(shaders)) == 39
    samples = re.findall(r"^sound/jk3/(\S+\.wav)$", bank, re.M)
    assert len(samples) == len(set(samples)) == 71
    for speed in ("walk", "run"):
        for stem in ("saberdroid/droid", "mark1/misc/mark1_fs"):
            assert f"chars/{stem}_{speed}_" in shaders
            for number in range(1, 5):
                assert f"chars/{stem}_{speed}_{number}.wav" in samples
    staff = re.search(r"^jk3/anim/weapons/tusken_staff/swing\n\{([^}]+)\}", bank, re.M)
    assert staff and re.findall(r"^sound/jk3/(\S+)$", staff[1], re.M) == [
        f"weapons/tusken_staff/swing{i}.wav" for i in range(1, 5)]
    for first in (1, 4, 7):
        group = re.search(rf"^jk3/anim/weapons/saber/saberhup_{first}_{first + 2}\n\{{([^}}]+)\}}", bank, re.M)
        assert group and re.findall(r"^sound/jk3/(\S+)$", group[1], re.M) == [
            f"weapons/saber/saberhup{i}.wav" for i in range(first, first + 3)], first
    assert "weapons/saber/saberhitwall1.wav" in samples
    assert sum(sample.startswith("player/footsteps/stone_step") for sample in samples) == 4
    for sample in samples:
        assert "/" in sample and not sample.startswith(("step_", "anim_")), sample
        assert (game / "sound/jk3" / sample).stat().st_size > 44, sample
    joints = None
    for family, counts in FAMILIES.items():
        name = f"jedi_{family}"
        mesh = (game / f"models/jk3/{name}.md5mesh").read_text()
        rig = re.findall(r'^"(\w+)" (-?\d+) \(', mesh, re.M)
        if joints is None:
            joints = rig
        assert rig == joints and len(joints) == 54, name
        definition = (game / f"def/jk3_character_{name}.def").read_text()
        check_walk_rig(rig, definition, name)
        assert {"origin", "Motion", "pelvis", "lower_lumbar", "thoracic", "cervical", "cranium",
                "face", "jaw", "rhang_tag_bone", "lhang_tag_bone"} <= dict(rig).keys(), name
        for prefix, filename in (("", None), ("cin_", None), ("cin_yavin1b_", "jk3_yavin1b_cast.def"),
                                 ("cin_academy1_", "jk3_academy1_cast.def")):
            if filename and not (game / "def" / filename).is_file():
                continue
            text = (game / "def" / filename).read_text() if filename else definition
            role = prefix + name + "_model"
            body = re.search(rf"^model {role}\s*\{{(.*?)(?=^(?:model|entityDef) |\Z)", text, re.S | re.M)
            assert body and f"mesh models/jk3/{name}.md5mesh" in body[1], role
            assert {"ik_pose", "idle", "walk", "run", "death", "FACE_TALK1", "FACE_TALK2",
                    "FACE_TALK3", "FACE_TALK4"} <= set(re.findall(r"^anim (\w+) ", body[1], re.M)), role
            check_steps(body[1], role)
            check_animation_sounds(body[1], role, shaders)
            if not prefix:
                for pose in ("BOTH_FORCEWALLRUNFLIP_START", "BOTH_FORCEWALLRUNFLIP_END",
                             "BOTH_FORCEWALLRUNFLIP_ALT", "BOTH_WALL_FLIP_BACK2"):
                    assert body[1].count(f"anim {pose} ") == 1, (role, pose)
        for role in (name, f"cin_{name}"):
            assert f"model {role}_model\n" in definition
        for clip in re.findall(r'anim \S+ "([^"]+)"', definition):
            assert (game / clip).is_file(), clip
        assert '"ik_numLegs" "2"' in definition
        assert ('"voice" "jaden_fmle"' if family.endswith("f") else '"voice" "jaden_male"') in definition
        skins = (game / f"skins/jk3/{name}.skin").read_text()
        parts = re.findall(rf"skin jk3/{name}/(head_\w+)_(torso_\w+)_(lower_\w+)\n", skins)
        assert tuple(len(set(group)) for group in zip(*parts)) == counts, name
        check_character_choices(family, definition, parts)
        assert len(parts) == len(set(parts)) == counts[0] * counts[1] * counts[2]
        slots = set(re.findall(r'shader "([^"]+)"', mesh))
        assert slots and slots == set(re.findall(r"^(\S+/surface_\d+) ", skins, re.M)), name
        for material in set(re.findall(r"textures/jk3/(\w+)/material", skins)):
            assert (game / f"materials/jk3/{material}.mtr").is_file(), material
        print(name, len(parts), len(slots))
        yield name, parts[-1]

    roles = set()
    meshes = set()
    clips = set()
    other_rigs = {}
    for path in (game / "def").glob("jk3_*.def"):
        text = path.read_text()
        for role, mesh_path, body in re.findall(
                r"^model (\w+)\n\{\nmesh (models/jk3/\S+\.md5mesh)\n((?:[^{}]|\{[^{}]*\})*)^\}", text, re.M):
            if role in {"cin_datapad_model", "cin_hilt_model", "cin_scepter_model", "cin_scepter_only_model",
                        "cin_comlink_model", "academy_pistol_model"}:
                continue
            mesh_file = game / mesh_path
            with mesh_file.open() as source:
                rig = re.findall(r'^"(\w+)" (-?\d+) \(', source.read(12000), re.M)
            assert rig, role
            # Campaign.cpp cycles one whole-body talking clip on the menu animator.
            portrait = path.name == "jk3_portraits.def"
            if portrait:
                assert role.startswith("portrait_") and re.findall(r"^anim (\w+) ", body, re.M) == ["talk"], role
            # Mounted guns and their broken models bind MD5 clips directly,
            # like view models. Their exporters do not write actor libraries.
            mounted = (role in {f"{path.stem}_model", f"{path.stem}_broken"}
                       and f"entityDef {path.stem}_binding\n" in text)
            if role.endswith("_view_model") or mounted:
                direct_clips = re.findall(r'^anim \S+ "?([^"\s]+)', body, re.M)
                assert direct_clips, role
                for clip in direct_clips:
                    assert other_rigs.setdefault(clip, rig) == rig, clip
                continue
            if rig != joints:
                # Specialist rigs use their own GLA. Never accept one in a cinematic Jaden role.
                assert not role.startswith(("cin_", "jedi_")) and role not in {"rosh_penin_model", "academy_reborn_model"}, role
                library = mesh_file.with_suffix(".q3anims").read_text().strip().strip('"')
                pairs = re.findall(r'^clip "([^"]+)" "([^"]+)"', (game / library).read_text(), re.M)
                assert pairs, role
                for _, clip in pairs:
                    assert other_rigs.setdefault(clip, rig) == rig, clip
                continue
            if not portrait:
                assert "channel head ( *face )" in body, role
                expressions = re.findall(r"^anim (FACE_\w+) ", body, re.M)
                assert len(expressions) == 9 and set(expressions) == {
                    "FACE_ALERT", "FACE_DEAD", "FACE_SMILE", "FACE_FROWN", *(f"FACE_TALK{i}" for i in range(5))
                }, role
            if role in {"rosh_penin_model", "academy_reborn_model"}:
                check_steps(body, role)
                for pose in ("BOTH_DEADFLOP1", "BOTH_DEADFLOP2"):
                    assert body.count(f"anim {pose} ") == 1, (role, pose)
                assert '"terrain_foot_placement" "1"' in text and '"ik_numLegs" "2"' in text, role
            if role in {"rosh_penin_model", "academy_reborn_model", "y1b_trooper_model", "duelist_reborn_new_model",
                        "duelist_tusken_model", "duelist_tuskensniper_model", "duelist_noghri_model"} or path.name == "jk3_intro.def":
                check_animation_sounds(body, role, shaders)
            roles.add(role)
            meshes.add(mesh_path)
            clips.update(re.findall(r'anim \S+ "([^"]+)"', body))
    if (game / "def/jk3_duelists.def").is_file():
        for speaker in ("kyle", "kyle_boss"):
            check_frame_voice(game, speaker)
        assert {"duelist_reborn_new_model", "duelist_tusken_model", "duelist_tuskensniper_model"} <= roles
        tusken = (game / "def/jk3_duelist_tusken.def").read_text()
        sniper = (game / "def/jk3_duelist_tuskensniper.def").read_text()
        assert (tusken + sniper).count("entityDef walk_ik/models/jk3/duelist_tusken.md5mesh") == 1
        assert "jk3/npc/tusken/anger" in (game / "sound/jk3_tusken.sndshd").read_text()
    libraries = set()
    for mesh in meshes:
        binding = (game / mesh).with_suffix(".q3anims")
        libraries.add(binding.read_text().strip().strip('"'))
    for library in libraries:
        pairs = re.findall(r'^clip "([^"]+)" "([^"]+)"', (game / library).read_text(), re.M)
        assert {"BOTH_RUN1", "BOTH_WALK1", "FACE_TALK1"} <= {name for name, _ in pairs}, library
        print(len(pairs), "named clips", library)
        clips.update(clip for _, clip in pairs)
    assert clips.isdisjoint(other_rigs), "A specialist or view clip also targets the Jaden rig"
    for clip in clips | other_rigs.keys():
        with (game / clip).open() as source:
            hierarchy = source.read(8000).split("hierarchy {", 1)[1].split("}", 1)[0]
            assert re.findall(r'^"(\w+)" (-?\d+) ', hierarchy, re.M) == other_rigs.get(clip, joints), clip
    assert len(roles) >= 33 and len(meshes) >= 25 and clips
    print(len(roles), "roles", len(meshes), "meshes", len(clips), "compatible animations",
          len(other_rigs), "specialist and view clips")


def check_masks():
    """Optional offline image check, using Pillow only for reading and comparison."""
    from PIL import Image, ImageChops

    game = RUNTIME / "jkx"
    count = 0
    for tint_path in (game / "textures/jk3").glob("jedi_*_part_*/image_0_tint.png"):
        material = (game / "materials/jk3" / (tint_path.parent.name + ".mtr")).read_text()
        assert material.count("blend diffusemap") == 2 and "image_0_fixed.png" in material
        with (Image.open(tint_path.with_name("image_0.png")) as source, Image.open(tint_path) as tint,
              Image.open(tint_path.with_name("image_0_fixed.png")) as fixed):
            rgb = source.convert("RGB")
            neutral = Image.composite(rgb, Image.new("RGB", rgb.size), source.getchannel("A"))
            assert not ImageChops.difference(neutral, fixed).getbbox(), tint_path
            assert not ImageChops.difference(ImageChops.subtract(rgb, neutral), tint).getbbox(), tint_path
        count += 1
    assert count == 95, count
    print(count, "verified tint masks")


FRAME_VOICE_SCRIPT = """scriptEvent float playBodyAnim( string clip );
scriptEvent float jkxHoldAnim();
namespace voiceFrames {
void begin() {
    entity kyle = sys.getEntity( "voice_kyle" );
    entity jaden = sys.getEntity( "player1" );
    if ( !jaden.playBodyAnim( "BOTH_A3_SPECIAL" ) ) { return; }
    jaden.startSoundShader( "sound/jk3/yavin1b_cue_38", 1 );
    sys.wait( 2.6 );
    if ( !jaden.playBodyAnim( "BOTH_A7_SOULCAL" ) ) { return; }
    sys.wait( 4.2 );
    if ( !jaden.playBodyAnim( "BOTH_VICTORY_STAFF" ) ) { return; }
    sys.wait( 5.3 );
    if ( !jaden.playBodyAnim( "BOTH_SHOWOFF_DUAL" ) ) { return; }
    sys.wait( 1.2 );
    if ( !jaden.playBodyAnim( "BOTH_VICTORY_DUAL" ) ) { return; }
    sys.wait( 4.3 );
    if ( !kyle.playBodyAnim( "BOTH_KYLE_MISS" ) ) { return; }
    sys.wait( 1 );
    if ( !kyle.playBodyAnim( "BOTH_KYLE_PA_3" ) || !jaden.playBodyAnim( "BOTH_PLAYER_PA_3" ) ) { return; }
    sys.wait( 6.5 );
    if ( !jaden.playBodyAnim( "BOTH_PLAYER_PA_1" ) || !jaden.jkxHoldAnim() ) { return; }
    sys.println( "VOICE_FRAMES_STARTED" );
}
}
"""


def check_voice_frames(log):
    assert "VOICE_FRAMES_STARTED" in log and "VOICE_FRAMES_DONE" in log and "ERROR:" not in log
    speech = re.findall(r"^JKX_FACE player1 ([1-4]) [\d.]+ BOTH_A3_SPECIAL BOTH_A3_SPECIAL \| ([^|]+) \|", log, re.M)
    assert len({jaw for _, jaw in speech if jaw != "-"}) >= 2, speech
    print("Jaden speech during BOTH_A3_SPECIAL", len(speech), "samples")
    pulses = re.findall(r"JKX_PUSH_BLUR actor=player1 time=(\d+)", log)
    assert len(set(pulses)) == len(pulses) == 11, pulses
    clashes = re.findall(r"JKX_BLADE_CLASH actor=player1 time=(\d+) bolted=(\d) particles=(\d+) runners=(\d+) sound=(\d)", log)
    assert len({item[0] for item in clashes}) == len(clashes) == 8, clashes
    assert all(bolt == sound == "1" and 11 <= int(count) <= 18 and int(runners) in (1, 2)
               for _, bolt, count, runners, sound in clashes), clashes
    for clip, frame, channel in (("BOTH_A3_SPECIAL", 29, "upper"),
                                 ("BOTH_A7_SOULCAL", 17, "lower"),
                                 ("BOTH_VICTORY_STAFF", 15, "upper_weapon")):
        command = f"framecmd: anim={clip} frame={frame} cmd=sound_{channel} "
        assert log.count(command) == 1, (command, log.count(command))
        print(clip, frame, channel)
    rows = re.findall(r"JKX_FRAME_VOICE actor=(\S+) profile=(\S+) key=(\S+) shader=(\S+) torso=(\S+) "
                      r"elapsed=(-?\d+) step=(\d+)", log)
    # First frame is numbered 1. Converted Raven libraries round each
    # frame interval up, including the final frozen PA1 pain cue.
    for actor, profile, clip, cue, frames, fps in (
            ("voice_kyle", "kyle", "BOTH_KYLE_MISS", "land1", (2,), 20),
            ("voice_kyle", "kyle", "BOTH_KYLE_PA_3", "jump1", (6, 119), 29),
            ("player1", "jaden_fmle", "BOTH_PLAYER_PA_3", "choke", (36, 55, 78), 29),
            ("player1", "jaden_fmle", "BOTH_PLAYER_PA_1", "pain75", (86,), 29)):
        key = f"snd_jk3frame_0_{cue}"
        voice = (RUNTIME / f"jkx/def/jk3_{profile}_voice.def").read_text()
        shader = re.search(rf'^"{key}" "([^"]+)"$', voice, re.M)
        assert shader and shader[1].startswith(f"jk3/npc/{profile}/"), (profile, key)
        matches = [row for row in rows if row[0] == actor and row[2] == key and row[4] == clip]
        assert len(matches) == len(frames), (clip, cue, matches, frames)
        for row, frame in zip(matches, frames, strict=True):
            assert row[1] == profile and row[3] == shader[1], (row, shader[1])
            due = (frame - 1) * ((1000 + fps - 1) // fps)
            elapsed, step = map(int, row[-2:])
            assert due <= elapsed < due + step, (row, due)
            assert re.search(rf"framecmd: anim=\S+ frame={frame} cmd=\S+ parm={key}\b", log), (clip, frame, key)
            print(actor, clip, frame, row[3], elapsed, "ms")


def live_voice_frames(q4):
    for speaker in ("jaden_fmle", "kyle"):
        check_frame_voice(RUNTIME / "jkx", speaker)
    label = "character-voice-frames"
    commands = ["developer 1", "d_animation 3", "com_skipLoadingContinue 1", "com_showFPS 1", "com_showLightCount 1",
                "set g_char_model jedi_tf", "set g_char_skin_head head_a1", "set g_char_skin_torso torso_a1",
                "set g_char_skin_legs lower_a1", "devmap jk3/yavin1b", "waitMsec 9500", "god", "notarget",
                "pm_thirdPerson 1",
                'spawn academy_kyle name voice_kyle origin "368 -4656 470" angle 180 ignore_enemies 1',
                "waitMsec 400", "g_showFrameCmds 1", "testMission call voiceFrames::begin configs/check_voice.script",
                "waitMsec 29600", "g_showFrameCmds 0", "echo VOICE_FRAMES_DONE", "quit"]
    cfg = PROFILE / "jkx/configs/check_voice.cfg"
    fixture = cfg.with_suffix(".script")
    cfg.parent.mkdir(parents=True, exist_ok=True)
    (PROFILE / f"{label}-process.log").unlink(missing_ok=True)
    with fixture.open("x", encoding="ascii") as script:
        script.write(FRAME_VOICE_SCRIPT)
    try:
        with cfg.open("x", encoding="ascii") as script:
            script.write("\n".join(commands) + "\n")
        try:
            log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                             PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                             ["+exec", "configs/" + cfg.name], 240, visible=True)
        finally:
            cfg.unlink()
    finally:
        fixture.unlink()
    check_voice_frames(log)


def live_expressions(q4, outcast):
    """Execute the same actor events that the ICARUS translator emits."""
    actor = "tavion" if outcast else "voice_kyle"
    label = "character-face-" + ("jk2" if outcast else "jk3")
    commands = ["developer 1", "com_skipLoadingContinue 1", "com_showFPS 1", "com_showLightCount 1",
                "devmap jk2/pit2" if outcast else "devmap jk3/yavin1b",
                "waitMsec 2000" if outcast else "waitMsec 9500", "god", "notarget", "pm_thirdPerson 1"]
    if not outcast:
        commands.append('spawn academy_kyle name voice_kyle origin "368 -4656 470" angle 180 ignore_enemies 1')
    commands += ["waitMsec 500", "testMission call faceTest::begin configs/check_face.script",
                 "waitMsec 2400", "echo FACE_TEST_END", "quit"]
    cfg = PROFILE / "jkx/configs/check_face.cfg"
    cfg.parent.mkdir(parents=True, exist_ok=True)
    fixture = cfg.with_suffix(".script")
    script = """scriptEvent float jkxSetActor( string field, float value );
namespace faceTest {
void run( entity actor ) {
    if ( !actor.jkxSetActor( "SET_FACEEYESCLOSED", 0 ) ) { return; }
    sys.wait( 0.12 );
    if ( actor.getFloatKey( "facial_blink" ) > -90000000 ) { return; }
    if ( !actor.jkxSetActor( "SET_FACEEYESOPENED", 0 ) ) { return; }
    sys.wait( 0.12 );
    if ( actor.getFloatKey( "facial_blink" ) <= sys.getTime() * 1000 ) { return; }
    if ( !actor.jkxSetActor( "SET_FACEFROWN", 2.5 ) ) { return; }
    sys.println( "FACE_HOLD " + ( actor.getFloatKey( "HOLD_KEY" ) + sys.getTime() * 1000 ) );
    if ( !actor.jkxSetActor( "SET_FACENORMAL", 2.5 ) ) { return; }
    sys.println( "FACE_RESET " + ( actor.getFloatKey( "facial_blink" ) - sys.getTime() * 1000 )
        + " " + ( actor.getFloatKey( "facial_aux" ) - sys.getTime() * 1000 )
        + " " + ( actor.getFloatKey( "facial_frown" ) - sys.getTime() * 1000 ) );
}
void begin() {
    run( sys.getEntity( "player1" ) );
    run( sys.getEntity( "NPC_NAME" ) );
}
}
""".replace("NPC_NAME", actor).replace("HOLD_KEY", "facial_frown" if outcast else "facial_aux")
    (PROFILE / f"{label}-process.log").unlink(missing_ok=True)
    with fixture.open("x", encoding="ascii") as output:
        output.write(script)
    try:
        with cfg.open("x", encoding="ascii") as output:
            output.write("\n".join(commands) + "\n")
        try:
            log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                             PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                             ["+exec", "configs/" + cfg.name], 240, visible=True, render_api="vulkan")
        finally:
            cfg.unlink()
    finally:
        fixture.unlink()
    holds = re.findall(r"FACE_HOLD ([-.\d]+)", log)
    resets = re.findall(r"FACE_RESET ([-.\d]+) ([-.\d]+) ([-.\d]+)", log)
    print(label, holds, resets)
    assert "FACE_TEST_END" in log and "ERROR:" not in log and len(holds) == len(resets) == 2
    assert all(abs(float(hold) + 2500) < 1 for hold in holds)
    for blink, aux, frown in resets:
        assert 3000 <= float(blink) <= 5000 and 6000 <= float(aux) <= 10000
        if outcast:
            assert 8500 <= float(frown) <= 12500


def live_gestures(q4, outcast=False):
    """Use console requests and real movement input. Inspect the live animator and campaign holds."""
    label = "character-outcast-gestures" if outcast else "character-gestures"
    if outcast:
        commands = ["developer 1", "d_animation 2", "d_weapon 2", "com_skipLoadingContinue 1", "com_showFPS 1", "com_showLightCount 1",
                    "devmap jk2/pit2", "waitMsec 2000", "god", "notarget", "pm_thirdPerson 1",
                    "testWeaponScope weapon_saber", "waitMsec 1800", "openq4_testInput 0"]
    else:
        commands = ["developer 1", "d_animation 2", "d_weapon 2", "com_skipLoadingContinue 1", "com_showFPS 1", "com_showLightCount 1",
                    "set g_char_model jedi_tf", "set g_char_skin_head head_a1", "set g_char_skin_torso torso_a1",
                    "set g_char_skin_legs lower_a1", "g_fighting_style 2", "g_saber single_1", "g_saber2 none",
                    "devmap jk3/yavin1b", "waitMsec 9500", "god", "notarget", "give all", "pm_thirdPerson 1",
                    "testWeaponScope weapon_saber", "waitMsec 1800", "openq4_testInput 0"]
    samples = []

    def sample(name, *actions):
        samples.append(name)
        commands.extend((f"echo GESTURE_{name}", *actions, "testMission player1"))

    if outcast:
        sample("READY", "bow", "waitMsec 150")
        sample("TAUNT", "taunt", "waitMsec 170")
        sample("REPEAT", "taunt", "waitMsec 150")
        sample("RECOVER", "waitMsec 6600")
        sample("VICTORY", "victory", "waitMsec 250")
    else:
        sample("READY")
        sample("ENGAGE", "taunt", "waitMsec 170")
        sample("BUSY", "bow", "waitMsec 140")
        sample("EXPIRED", "waitMsec 1200")
        sample("BOW", "bow", "waitMsec 160")
        sample("ROOTED", "openq4_testInput 320 forward 127", "waitMsec 240")
        sample("CANCEL", "openq4_testInput 70 crouch", "waitMsec 280", "openq4_testInput 0")
        sample("MEDITATE", "waitMsec 550", "meditate", "waitMsec 1850")
        sample("ENDING", "openq4_testInput 70 crouch", "waitMsec 145")
        sample("RECOVER", "openq4_testInput 0", "waitMsec 750")
        sample("FLOURISH", "flourish", "waitMsec 180")
        sample("GLOAT", "waitMsec 1400", "gloat", "waitMsec 180")
        sample("DUAL", "openq4_testInput 70 crouch", "waitMsec 750", "saber single_2 single_3",
               "waitMsec 900", "taunt", "waitMsec 200")
        sample("STAFF", "openq4_testInput 70 crouch", "waitMsec 750", "saber dual_1",
               "waitMsec 900", "taunt", "waitMsec 200")
        sample("DONE", "openq4_testInput 70 crouch", "waitMsec 750", "openq4_testInput 0")
    commands += ["echo GESTURE_FINISHED", "quit"]
    cfg = PROFILE / "jkx/configs/check_character_gestures.cfg"
    cfg.parent.mkdir(parents=True, exist_ok=True)
    (PROFILE / f"{label}-process.log").unlink(missing_ok=True)
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands) + "\n")
    try:
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                         ["+exec", "configs/" + cfg.name], 240, visible=True, render_api="vulkan")
    finally:
        cfg.unlink()
    assert "GESTURE_FINISHED" in log and "ERROR:" not in log and "JKX_ANIMATION_UNAVAILABLE" not in log
    rows = {}
    chunks = {}
    for name in samples:
        chunk = log.split("GESTURE_" + name, 1)[1].split("GESTURE_", 1)[0]
        chunks[name] = chunk
        held = re.search(r"testMissionClient: .*torsoHold=(-?\d+) legsHold=(-?\d+)", chunk)
        pose = re.search(r"testMissionAnim: name=player1 .* time=(\d+) start=(-?\d+) end=(-?\d+) "
                         r"legsClip=(\S+) torsoClip=(\S+)", chunk)
        assert pose and held, (name, chunk[-1200:])
        rows[name] = (*map(int, pose.groups()[:3]), pose[4], pose[5], *map(int, held.groups()))
        print(name, *rows[name])

    if outcast:
        now, start, end, legs, torso, upper, lower = rows["TAUNT"]
        assert legs == torso == "BOTH_GESTURE1" and start <= now < end, rows
        assert end - start == 6450 and upper == lower == start + 6500, rows
        assert rows["REPEAT"][1:] == rows["TAUNT"][1:], rows
        for name in ("READY", "RECOVER", "VICTORY"):
            assert rows[name][5:] == (0, 0) and "BOTH_GESTURE1" not in rows[name][3:5], rows
        assert "JKX_SABER_TOGGLE active=0" in chunks["VICTORY"], rows
        assert "Missing Kyle victory line" not in log
        return

    # CG_NewClientInfo gives Jaden no Jedi speech set. Both retail
    # Jaden banks lack numbered combat lines, even though taunt.mp3 exists.
    for name in samples:
        banks = re.findall(r"JKX_TAUNT_VOICE actor=player1 profile=jaden_fmle bank=(\w+) variant=[123] sample=-1",
                           chunks[name])
        if name in ("ENGAGE", "DUAL", "STAFF"):
            assert banks in (["taunt"], ["anger"]), (name, banks)
        elif name == "FLOURISH":
            assert banks in (["deflect"], ["gloat"]), banks
        elif name == "GLOAT":
            assert banks == ["victory"], banks
        else:
            assert "JKX_TAUNT_VOICE" not in chunks[name], name

    # The 20 Hz MD5 clips have one interval fewer than samples. An explicit
    # meditation hold outlives its clip and exits through a separate one-shot.
    for name, clip, duration in (("ENGAGE", "BOTH_ENGAGETAUNT", 1100), ("BUSY", "BOTH_ENGAGETAUNT", 1100),
                                 ("BOW", "BOTH_BOW", 2200), ("ROOTED", "BOTH_BOW", 2200),
                                 ("MEDITATE", "BOTH_MEDITATE", 1500), ("ENDING", "BOTH_MEDITATE_END", 500),
                                 ("FLOURISH", "BOTH_SHOWOFF_MEDIUM", 950), ("GLOAT", "BOTH_VICTORY_MEDIUM", 3250),
                                 ("DUAL", "BOTH_DUAL_TAUNT", 5000), ("STAFF", "BOTH_STAFF_TAUNT", 5000)):
        now, start, end, legs, torso, upper, lower = rows[name]
        assert torso == clip and end - start == duration and start <= now, (name, rows[name])
        if name == "MEDITATE":
            assert now > end and upper == lower == -1 and legs == clip, rows[name]
        elif clip == "BOTH_ENGAGETAUNT":
            assert legs != torso and not lower and upper == end > now, rows[name]
        else:
            assert legs == clip and upper == lower == end > now, (name, rows[name])
    assert rows["ENGAGE"][1:3] == rows["BUSY"][1:3], rows
    assert rows["CANCEL"][0] < rows["BOW"][2], rows
    for name, previous in (("READY", None), ("EXPIRED", "ENGAGE"), ("CANCEL", "BOW"),
                           ("RECOVER", "ENDING"), ("DONE", "STAFF")):
        row = rows[name]
        assert row[-2:] == (0, 0) and (not previous or rows[previous][4] not in row[3:5]), (name, row)
    def position(name):
        return re.search(r"testMission: name=player1 .*?origin=\(([^)]+)\)", chunks[name])[1].split()[:2]
    assert position("BOW") == position("ROOTED")
    assert "JKX_SABER_TOGGLE active=0" in chunks["BOW"]
    assert "JKX_SABER_TOGGLE active=1" in chunks["FLOURISH"]


def live_equipment(q4):
    # The saber holsters immediately. Swap once after selection but before
    # Weapon_Combat, then during the pistol's animated putaway on the way back.
    label = "character-equipment"
    commands = ["developer 1", "com_skipLoadingContinue 1", "com_showFPS 1", "com_showLightCount 1",
                "set g_char_model jedi_tf", "set g_char_skin_head head_a1", "set g_char_skin_torso torso_a1",
                "set g_char_skin_legs lower_a1", "set g_saber single_1", "set g_saber2 none",
                "devmap jk3/yavin1b", "waitMsec 9500", "god", "notarget", "give all", "pm_thirdPerson 1",
                "testWeaponScope weapon_saber", "waitMsec 1800", "echo GEAR_START", "testMission player1",
                "testWeaponScope weapon_bryar", "testMission player1", "playerModel jedi_hm head_a1 torso_a1 lower_a1",
                "testMission player1", "waitMsec 1800", "testMission player1",
                "testWeaponScope weapon_saber", "waitMsec 50", "testMission player1",
                "playerModel jedi_zf head_a1 torso_a1 lower_a1", "testMission player1", "waitMsec 1800",
                "testMission player1", "echo GEAR_END", "quit"]
    cfg = PROFILE / "jkx/configs/check_character_equipment.cfg"
    cfg.parent.mkdir(parents=True, exist_ok=True)
    (PROFILE / f"{label}-process.log").unlink(missing_ok=True)
    with cfg.open("x", encoding="ascii") as script:
        script.write("\n".join(commands) + "\n")
    try:
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                         ["+exec", "configs/" + cfg.name], 240, visible=True)
    finally:
        cfg.unlink()
    assert "GEAR_START" in log and "GEAR_END" in log and "ERROR:" not in log
    segment = log.split("GEAR_START", 1)[1].split("GEAR_END", 1)[0]
    models = re.findall(r"testMissionTitle: name=player1 mission=jk3 effective=jk3 model=jedi_(\w+)_model", segment)
    assert models == ["tf", "tf", "hm", "hm", "hm", "zf", "zf"], models
    times = re.findall(r"testMissionAnim: name=player1 .*? time=(\d+)", segment)
    assert len(times) == 7 and times[1] == times[2] and times[4] == times[5], times
    samples = re.findall(r"testMissionEquipment: current=(\d+) ideal=(\d+) ready=(\d) lowering=(\d) "
                         r"third=1 bound=1 world=(\d+) mesh=(\S+)", segment)
    states = [tuple(map(int, row[:4])) for row in samples]
    saber, pistol = 2, 0
    assert states == [(saber, saber, 1, 0), (saber, pistol, 1, 0), (saber, pistol, 1, 0),
                      (pistol, pistol, 1, 0), (pistol, saber, 0, 1), (pistol, saber, 0, 1),
                      (saber, saber, 1, 0)], states
    assert len({row[4] for row in samples}) == 1, samples
    meshes = [row[5].lower() for row in samples]
    assert "single_1" in meshes[0] and "bryar_world" in meshes[3], meshes
    assert meshes == [meshes[0]] * 3 + [meshes[3]] * 3 + [meshes[0]], meshes
    print("Yavin1b third-person equipment", list(zip(times, models, samples)))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path)
    parser.add_argument("--retail-events", type=Path, help="Compare the six player rigs with Academy assets1.pk3")
    parser.add_argument("--cinematics", action="store_true", help="Load each family in the Yavin transport scene")
    parser.add_argument("--pixels", action="store_true", help="Verify reconstructed tint layer pixels with Pillow")
    parser.add_argument("--voice-frames", action="store_true", help="Check Jaden and Kyle frame cues on Yavin1b")
    parser.add_argument("--equipment", action="store_true", help="Swap Jaden families during a Yavin1b weapon change")
    parser.add_argument("--gestures", action="store_true", help="Exercise Academy taunt commands on Yavin1b")
    parser.add_argument("--outcast-gestures", action="store_true", help="Exercise Outcast taunt and victory on Pit2")
    parser.add_argument("--expressions", choices=("jk2", "jk3"), help="Script player and NPC facial deadlines")
    args = parser.parse_args()
    if args.expressions:
        if not args.q4 or any((args.equipment, args.cinematics, args.pixels, args.voice_frames, args.gestures,
                               args.outcast_gestures, args.retail_events)):
            parser.error("--expressions requires --q4 and a separate run")
        live_expressions(args.q4, args.expressions == "jk2")
        return
    if args.retail_events:
        check_retail_frames(args.retail_events)
    if args.outcast_gestures:
        if not args.q4 or args.equipment or args.cinematics or args.pixels or args.voice_frames or args.gestures:
            parser.error("--outcast-gestures requires --q4 and a separate run")
        live_gestures(args.q4, outcast=True)
        return
    if args.gestures:
        if not args.q4 or args.equipment or args.cinematics or args.pixels or args.voice_frames:
            parser.error("--gestures requires --q4 and a separate run")
        live_gestures(args.q4)
        return
    if args.equipment:
        if not args.q4 or args.cinematics or args.pixels or args.voice_frames:
            parser.error("--equipment requires --q4 and a separate run")
        live_equipment(args.q4)
        return
    if args.voice_frames:
        if not args.q4 or args.cinematics or args.pixels:
            parser.error("--voice-frames requires --q4 and a separate run")
        live_voice_frames(args.q4)
        return
    if args.pixels:
        check_masks()
    cases = list(inventory())
    if not args.q4:
        return
    commands = ["com_skipLoadingContinue 1", "developer 1", "d_animation 2", "devmap jk3/yavin1b", "waitMsec 9500",
                "god", "notarget", "pm_thirdPerson 1", "testMission player1"]
    commands += ["playerModel jedi_rm head_c1 torso_g1 lower_e1", "playerTint 100 180 230",
                 "echo CHECK_CHOICE_BEGIN", "playerModel list", "playerModel next species", "playerModel", "playerTint",
                 "playerModel select head 7", "playerModel prev torso", "playerModel select legs 3",
                 "playerTint next", "playerModel select head 8", "playerTint select 6",
                 "playerModel", "playerTint", "playerModel next", "playerModel", "playerTint", "echo CHECK_CHOICE_END"]
    for model, parts in cases:
        commands += ["echo CHECK_SWAP_BEGIN", "testMission player1", "playerModel " + " ".join((model, *parts)),
                     "playerTint 100 180 230", "testMission player1", "echo CHECK_SWAP_END", "wait 30",
                     "testMission player1", "playerModel", "playerTint"]
    commands += ["playerModel jedi_tf invalid torso_a1 lower_a1", "playerModel",
                 "saveGame character_swap", "wait 30", "set g_char_model jedi_hm",
                 "loadGame character_swap", "wait 60", "echo CHECK_RESTORED",
                 "testMission player1", "playerModel", "playerTint", "echo CHARACTERS_DONE", "quit"]
    if args.cinematics:
        commands = ["developer 1", "d_animation 2", "com_skipLoadingContinue 1", "com_skipModVideos 1"]
        for model, (head, torso, legs) in cases:
            commands += [f"set g_char_model {model}", f"set g_char_skin_head {head}",
                         f"set g_char_skin_torso {torso}", f"set g_char_skin_legs {legs}",
                         "devmap jk3/yavin1", "waitMsec 3200", "testMission player1"]
        commands += ["devmap jk2/pit", "waitMsec 2000", "testMission player1",
                     "devmap jk3/yavin1b", "waitMsec 3200", "testMission player1", "echo CHARACTERS_DONE", "quit"]
    (PROFILE / "character-test-process.log").unlink(missing_ok=True)
    cfg = PROFILE / "jkx/configs/check_character.cfg"
    with cfg.open("x", encoding="ascii") as script:
        script.write("\n".join(commands) + "\n")
    try:
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, args.q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", "character-test",
                         ["+exec", "configs/" + cfg.name], 240, visible=True)
    finally:
        cfg.unlink()
    assert "CHARACTERS_DONE" in log and "ERROR:" not in log
    assert "Ignoring incompatible walk IK" not in log and "Incompatible Academy player bindings" not in log
    for model, parts in cases:
        assert f"effective=jk3 model={model}_model" in log, model
        assert f"jk3/{model}/" + "_".join(parts) in log
    if args.cinematics:
        for model, parts in cases:
            appearance = "jk3/" + model + "/" + "_".join(parts)
            voice = "jaden_fmle" if model.endswith("f") else "jaden_male"
            assert f"Academy character cin_{model}_model {appearance} voice={voice}" in log, model
        assert "effective=jk2 model=" in log and "effective=jk3 model=jedi_zf_model" in log.split("effective=jk2 model=")[-1]
        return
    choices = log.split("CHECK_CHOICE_BEGIN", 1)[1].split("CHECK_CHOICE_END", 1)[0]
    assert re.findall(r"playerModel species \d+ (jedi_\w+)", choices) == sorted(name for name, _ in cases)
    assert re.findall(r"playerModel (jedi_\w+ head_\w+ torso_\w+ lower_\w+)", choices) == [
        "jedi_tf head_a1 torso_a1 lower_a1", "jedi_tf head_b4 torso_f1 lower_d1", "jedi_zf head_a1 torso_a1 lower_a1"]
    assert re.findall(r"playerTint (\d+ \d+ \d+)", choices) == ["255 235 100", "62 155 255", "255 255 255"]
    swaps = re.findall(r"CHECK_SWAP_BEGIN(.*?)CHECK_SWAP_END", log, re.S)
    assert len(swaps) == len(cases), len(swaps)
    for (model, _), segment in zip(cases, swaps, strict=True):
        # Same tick, same clock and channels, including a skin-only change.
        poses = re.findall(r"testMissionAnim: name=player1 anim= torso=\S+ time=(\d+) start=(\d+) "
                           r"end=(-?\d+) legsClip=(\S+) torsoClip=(\S+)", segment)
        assert len(poses) == 2 and poses[0] == poses[1], (model, poses)
        assert f"effective=jk3 model={model}_model" in segment.split("testMissionAnim:", 1)[1]
    assert "testMissionAnim: name=player1 anim=idle " not in log
    assert "Invalid Academy character" in log
    restored = log.split("CHECK_RESTORED")[-1]
    assert "model=jedi_zf_model" in restored and "playerTint 100 180 230" in restored
    assert "playerModel jedi_zf " + " ".join(cases[-1][1]) in restored
    assert "unknown NPC voice profile 'jaden" not in log and "unknown general material parameter 'nodraw'" not in log


if __name__ == "__main__":
    main()
