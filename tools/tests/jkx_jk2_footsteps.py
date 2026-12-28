# Copyright (C) 2026 JKX
"""Verify Outcast gait commands in staged SP and MP model declarations."""

import argparse
from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[2]

# One-based equivalents of Outcast LOWERSOUNDS offsets.
GAITS = {
    "WALK1": [7, 21], "WALK2": [6, 19], "RUN1": [9, 21], "RUN2": [9, 21],
    "WALKBACK1": [4, 11], "WALKBACK2": [4, 11], "RUNBACK1": [4, 9], "RUNBACK2": [4, 9],
}
KYLE = GAITS | {
    "WALK7": [6, 16], "WALL_FLIP_LEFT": [2, 5], "WALL_FLIP_RIGHT": [2, 5],
    "WALL_RUN_LEFT": [5, 9, 13, 17], "WALL_RUN_RIGHT": [5, 9, 13, 17], "WALL_FLIP_BACK1": [2, 3, 6],
}
JEDI = GAITS | {"WALL_RUN_LEFT": [6, 10, 14, 18], "WALL_RUN_RIGHT": [6, 10, 14, 18],
                "WALL_FLIP_BACK1": [2, 4, 8]}
ARMORED = JEDI | {"DEATH13": [13, 18, 50, 51], "DEATH17": [44, 51],
                  "DEATH18": [21, 22, 39], "DEATH19": [21, 22, 39]}


def verify_mech(game: Path) -> None:
    model = game / "def/jk2_galak_mech.def"
    bank = game / "sound/jk2_galak_mech_frames.sndshd"
    if not (game / "models/jk2/galak_mech.q3anims").exists():
        assert not model.exists() and not bank.exists(), "Galak cue bundle without its rig"
        return
    text = model.read_text()
    aliases = re.findall(r'^anim (\w+) "models/jk2/galak_mech_(\w+)\.md5anim"', text, re.M)
    assert aliases == [(a, a) for a in ("idle", "walk", "run", "pain", "death")], aliases
    bank_text = bank.read_text()
    shaders = re.findall(r"^jk2/anim/\S+$", bank_text, re.M)
    files = re.findall(r"^sound/\S+\.wav$", bank_text, re.M)
    assert len(shaders) == len(set(shaders)) == 12, shaders
    assert len(files) == len(set(files)) == 22 and all((game / path).is_file() for path in files), files
    assert all(path.startswith("sound/jk2/") and not path.startswith("sound/jk2/anim/") for path in files)
    cues = {}
    for name, body in re.findall(r"^anim (\w+) \S+\s*\{([^}]*)\}", text, re.M):
        rows = re.findall(r"^frame (\d+) sound_(upper|lower) (\S+)$", body, re.M)
        assert all(shader in shaders for _, _, shader in rows), rows
        assert name not in cues and len(rows) == len(set(rows)), name
        cues[name] = sorted((int(frame), part, shader.split("/")[-1]) for frame, part, shader in rows)
    for name in ("walk", "run", "BOTH_WALK1", "BOTH_WALK2", "BOTH_RUN1"):
        assert cues[name] == [(6, "lower", "footstep"), (16, "lower", "footstep")], name
    for name in ("BOTH_WALKBACK1", "BOTH_RUNBACK1"):
        assert cues[name] == [(5, "lower", "footstep"), (15, "lower", "footstep")], name
    assert cues["death"] == cues["BOTH_DEATH1"] == [
        (23, "lower", "footstep"), (33, "lower", "footstep"), (41, "lower", "limp"),
        (62, "lower", "bodyland1"), (95, "lower", "bodyland2")]
    assert cues["BOTH_ATTACK2"] == [(2, "upper", "spinclaw")]
    assert cues["BOTH_ATTACK4"] == [(2, "upper", "servomove")]
    # The same absolute frame has both a helmet and servo row. First match wins.
    assert cues["BOTH_STAND1TO2"] == [(2, "upper", "servomove"), (22, "upper", "helmet"), (23, "upper", "helmet")]
    assert cues["BOTH_STAND2TO1"] == [(9, "upper", "helmet"), (10, "upper", "helmet"), (30, "upper", "servomove")]
    assert len(cues["BOTH_ALERT1"]) == 21 and cues["BOTH_ALERT1"][-1] == (85, "lower", "anger1")
    assert sum(map(len, cues.values())) == 53


def verify_actor_faces(game: Path, stem: str, count: int) -> None:
    text = (game / f"def/{stem}.def").read_text()
    models = re.findall(r"^model (\w+)\s*\{((?:[^{}]|\{[^{}]*\})*)^\}", text, re.M)
    assert len(models) >= count, stem
    for role, body in models[:count]:
        assert re.findall(r"^channel (.+)$", body, re.M) == [
            "torso ( *lower_lumbar *Motion -*face )", "legs ( *origin -*lower_lumbar -*Motion -*face )",
            "head ( *face )"], role
        mesh = game / re.search(r"^mesh (\S+)", body, re.M)[1]
        with mesh.open() as source:
            rig = re.findall(r'^"(\w+)" (-?\d+) \(', source.read(12000), re.M)
        assert {"face", "jaw"} <= dict(rig).keys(), role
        index = mesh.with_suffix(".q3anims").read_text().strip().strip('"')
        library = dict(re.findall(r'^clip "(FACE_\w+)" "([^"]+)"', (game / index).read_text(), re.M))
        poses = re.findall(r'^anim (FACE_\w+) "?([^"\s]+)', body, re.M)
        assert len(poses) == 8 and set(dict(poses)) == set(library), role
        for pose, path in poses:
            if pose in {"FACE_ALERT", "FACE_FROWN", "FACE_SMILE"}:
                assert path == library[pose], (role, pose)
            with (game / path).open() as source:
                hierarchy = source.read(8000).split("hierarchy {", 1)[1].split("}", 1)[0]
                assert re.findall(r'^"(\w+)" (-?\d+) ', hierarchy, re.M) == rig, (role, pose)


def verify(game: Path) -> None:
    verify_mech(game)
    for bank_name, cues in (("footsteps", ("boot", "clank")), ("jk2_mp_splash", ("splash",))):
        steps = (game / f"sound/{bank_name}.sndshd").read_text()
        for cue in cues:
            block = re.search(rf"^footstep_{cue}\n\{{([^}}]+)\}}", steps, re.M)
            waves = [f"sound/jk2/player/footsteps/{cue}{n}.wav" for n in range(1, 5)]
            assert block and re.findall(r"^sound/\S+\.wav$", block[1], re.M) == waves
            assert all((game / wave).stat().st_size > 44 for wave in waves)
    directory = game / "def"
    bank = (game / "sound/jk2_animation.sndshd").read_text()
    shaders = re.findall(r"^(jk2/anim/\S+)\n\{\n([^}]+)\}", bank, re.M)
    assert len(shaders) == len(dict(shaders)) == 27, len(shaders)
    samples = set()
    for name, body in shaders:
        stem, first, last = name.split("/", 3)[3].rsplit("_", 2)
        paths = re.findall(r"^sound/\S+\.wav$", body, re.M)
        assert paths == [f"sound/jk2/{stem}{i or ''}.wav" for i in range(int(first), int(last) + 1)], name
        assert all((game / path).is_file() for path in paths), paths
        samples.update(paths)
    assert len(samples) == 49, len(samples)

    def fixed_sounds(stem):
        text = re.split(r"^(?:entityDef|model) ", (directory / f"{stem}.def").read_text(), flags=re.M)[1]
        if stem == "jan_gameplay_media":
            sync = re.findall(r"^anim (\w+) \S+\s*\{[^}]*\bsync_cycle\b", text, re.M)
            assert sync == ["walk", "run"], sync
        cues = {}
        for clip, body in re.findall(r"^anim (\w+) \S+\s*\{([^}]*)\}", text, re.M):
            events = re.findall(r"^frame (\d+) sound_(upper|lower) (jk2/anim/\S+)$", body, re.M)
            if events:
                assert clip not in cues and len(events) == len(set(events)), (stem, clip)
                assert all(shader in dict(shaders) for _, _, shader in events), (stem, clip)
                cues[clip] = [(int(frame), part, shader) for frame, part, shader in events]
        trooper = stem in ("shuttle_guards", "stormtrooper_af_model")
        impact = "chars/stormtrooper/bodyfall_trooper_1_4" if trooper else "player/bodyfall_human_1_3"
        for i, frames in enumerate(([14], [14], [16], [20], [20], [15], [14], [18], [22, 41], [27, 53],
                                    [20, 41], [15], [34], [25], [16, 44], [26], [57], [69], [69], [34],
                                    [35], [7], [7], [16], [16]), 1):
            expected = [(frame, "lower", f"jk2/anim/0/{impact}") for frame in frames]
            assert cues[f"BOTH_DEATH{i}"] == expected, (stem, i)
            if f"anim death{i} " in text:
                assert cues[f"death{i}"] == expected, (stem, i)
        if "anim death " in text:
            assert cues["death"] == cues["BOTH_DEATH1"], stem
        shadow = stem.startswith("shadowtrooper")
        reborn = stem.startswith("reborn")
        voice = {"kyle_presentation": "kyle", "base_security": "io1", "jan_gameplay_media": "jan"}.get(stem, stem)
        voice = "st1" if trooper else "reborn1" if reborn else voice
        hand = [] if shadow else [
            (frame, "upper", f"jk2/anim/{chance}/chars/{voice}/misc/death_1_3")
            for frame, chance in ((26, 30), (65, 0), (89, 30), (101, 30))]
        if not trooper:
            hand.append((111, "upper", "jk2/anim/0/player/roll1_0_0"))
        assert cues["BOTH_RIGHTHANDCHOPPEDOFF"] == hand, (stem, hand)
        gesture = cues.get("BOTH_GESTURE1", [])
        if not trooper and stem not in ("jan_gameplay_media", "base_security"):
            assert [frame for frame, _, shader in gesture if "saberspinoff" in shader] == [
                31, 42, 48, 53, 57, 60, 63, 66, 69, 73], stem
        special = {"tavion": "taunt1", "desann": "confuse3", "reborn1": "victory1"}.get(voice)
        if special:
            assert (38, "upper", f"jk2/anim/0/chars/{voice}/misc/{special}_0_0") in gesture, stem
        if not trooper and stem != "base_security":
            assert cues["BOTH_FORCELEAP2_T__B_"] == [(23, "upper", "jk2/anim/0/weapons/saber/saberhup_7_9")]
        if stem == "kyle_presentation":
            assert cues["BOTH_MELEE1"] == cues["BOTH_MELEE2"] == [(3, "upper", "jk2/anim/0/weapons/melee/swing_1_4")]

    def commands(stem: str, clip: str, frames: list[int]) -> None:
        text = (directory / f"{stem}.def").read_text()
        if stem == "saber_styles":
            text = text.split("model kyle_mp_model\n", 1)[1]
        text = re.split(r"^(?:entityDef|model) ", text, flags=re.M)[1 if stem != "saber_styles" else 0]
        found = re.findall(rf"^anim {clip} (\S+)(?:\s*\{{([^}}]*)\}})?", text, re.M)
        assert len(found) == 1, (stem, clip, found)
        path, body = found[0]
        assert (game / path.strip('"')).is_file(), path
        actual = list(map(int, re.findall(r"^frame (\d+) footstep$", body, re.M)))
        assert frames == actual, (stem, clip, frames, actual)

    actors = {"kyle_presentation": KYLE, "jan_gameplay_media": GAITS, "base_security": GAITS,
              "stormtrooper_af_model": ARMORED, "shuttle_guards": ARMORED,
              "luke": JEDI, "tavion": JEDI}
    for path in directory.glob("*.def"):
        if path.stem in ("desann", "reborn", "rebornacrobat", "rebornforceuser", "rebornfencer", "rebornboss"):
            actors[path.stem] = JEDI
        elif path.stem in ("shadowtrooper", "shadowtrooper2"):
            actors[path.stem] = ARMORED
    for stem, steps in actors.items():
        fixed_sounds(stem)
        for clip, frames in steps.items():
            commands(stem, "BOTH_" + clip, frames)
        if stem != "kyle_presentation":
            gait = "2" if stem in ("shadowtrooper", "shadowtrooper2") or steps is JEDI else "1"
            for alias in ("walk", "run"):
                commands(stem, alias, steps[alias.upper() + gait])
        if stem == "stormtrooper_af_model":
            for number in (13, 17, 18, 19):
                commands(stem, f"death{number}", steps[f"DEATH{number}"])
        print(stem, sum(map(len, steps.values())), "authored step commands")

    for stem in set(actors) - {"shuttle_guards", "stormtrooper_af_model"}:
        verify_actor_faces(game, stem, 1)
    if (directory / "default_imperial.def").is_file():
        verify_actor_faces(game, "default_imperial", 1)
    for stem, count in (("cinematic_actors", 2), ("cinematic2_actors", 3), ("cinematic3_actors", 3)):
        if (directory / f"{stem}.def").is_file():
            verify_actor_faces(game, stem, count)

    cinematic = directory / "cinematic2_actors.def"
    if cinematic.is_file():
        text = cinematic.read_text()
        assert text.count(" footstep\n") == 8
        for actor in ("kyle", "imperial"):
            model = text.split(f"model cinematic2_{actor}_model\n", 1)[1].split("\nentityDef ", 1)[0]
            for clip in ("BOTH_WALK1", "walk"):
                path = f"models/jk2/cinematic2_{actor}_{clip.lower()}.md5anim"
                assert (game / path).is_file()
                assert f"anim {clip} {path}\n{{\nframe 7 footstep\nframe 21 footstep\n}}" in model, (actor, clip)

    # CG_InWalkingAnim and CG_RunLerpFrame have their own thresholds. Short
    # strafing clips cannot cross the second threshold. Flips clear SP cues.
    for clip, frames in {
        "WALK1": [4, 19], "WALK2": [4, 19], "RUN1": [4, 19], "RUN2": [4, 19],
        "WALKBACK1": [4, 19], "WALKBACK2": [4, 10], "RUNBACK1": [4, 10], "RUNBACK2": [4, 10],
        "RUNSTRAFE_LEFT1": [4], "RUNSTRAFE_RIGHT1": [4],
        "WALL_RUN_LEFT": [3, 9, 13, 17], "WALL_RUN_RIGHT": [3, 9, 13, 17],
        "WALL_FLIP_BACK1": [], "WALL_FLIP_LEFT": [], "WALL_FLIP_RIGHT": [],
    }.items():
        commands("saber_styles", "BOTH_" + clip, frames)
    channels = ("channel torso ( *upper_lumbar *Motion -*face )\n"
                "channel legs ( *origin -*upper_lumbar -*Motion -*face )\n"
                "channel head ( *face )\n")
    default = (directory / "saber_styles.def").read_text().split("model kyle_mp_model\n", 1)[1]
    assert "mesh models/jk2/kyle_gameplay.md5mesh\n" + channels in default
    assert "*upper_lumbar" not in (directory / "kyle_presentation.def").read_text()
    for suffix in ("models", "team_models"):
        path = directory / f"jk2mp_{suffix}.def"
        if path.exists():
            models = path.read_text()
            parents = re.findall(r"^inherit (\w+)$", models, re.M)
            assert set(parents) == {"kyle_mp_model"}, (suffix, set(parents))
            assert models.count(channels) == len(parents), suffix
    print("JK2MP independent thresholds and roster bindings verified")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", type=Path, default=ROOT / ".install/jkx")
    verify(parser.parse_args().game)
