# Copyright (C) 2026 JKX
"""Exercise Yavin1b retail runner links and controlled mission checkpoints."""
import argparse
from collections import Counter
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_kejim_campaign import compiled_geometry_crc
from convert_yavin import PROFILE, RUNTIME, map_dependencies, native_run, scene_entities


def check_bindings(maps):
    script = (maps / "yavin1b.script").read_text(encoding="ascii")
    game = maps.parents[1]
    with (maps / "yavin1b.sightgrid").open("rb") as grid:
        if grid.read(4) != b"STG1":
            raise ValueError("Invalid trooper sight grid")
    movies = (game / "def/jk3_opening_movies.def").read_text(encoding="ascii")
    for movie in re.findall(r'sys\.jkxVideoPlay\( "(jk3_\w+)"', script):
        if f"entityDef video_{movie}\n" not in movies or not (game / f"video/jk3/{movie[4:]}.roq").is_file():
            raise ValueError(f"Unbound Yavin movie {movie}")
    rows = map_dependencies("yavin1b", maps, scene_entities("yavin1b", maps))
    functions = Counter(re.findall(r"^void (\w+)\( entity owner \)", script, re.M))
    profiles = (game / "def/jk3_duelists.def").read_text(encoding="ascii")
    cultist = profiles.split("entityDef academy_cultist_saber\n", 1)[1].split("}", 1)[0]
    if '"death_af" "jk3_humanoid"' not in cultist or '"voice_profile" "cultist1"' not in cultist:
        raise ValueError("Cultist profile has incorrect voice or skeleton")
    for key in ("af/jk3_humanoid.af", "def/jk3_cultist1_voice.def", "sound/jk3_cultist1.sndshd"):
        if not (game / key).is_file():
            raise FileNotFoundError(key)
    aliases = set()
    runners = 0
    callbacks = 0
    for row in rows:
        source = row["source"]
        for e in row["converted"]:
            aliases.update(e.get(k, "").lower() for k in ("source_targetname", "spawn_actor_alias"))
            for k in ("function", "spawn_function", "death_function"):
                if k in e and functions[e[k].removeprefix("jk3::")] != 1:
                    raise ValueError((row["index"], k, e[k]))
        for key in ("spawn", "death"):
            program = source.get(key + "script")
            if not program:
                continue
            if program.lower() == "yavin1/spawn_silent" and row["index"] in (194, 195):
                # No such program in the source archives. Never bind kor1's namesake.
                if any(key + "_function" in e for e in row["converted"]):
                    raise ValueError(f"Unexpected replacement for {program}")
                continue
            expected = f"jk3::icarus_{key}_{row['index']}"
            if not any(e.get(key + "_function") == expected for e in row["converted"]):
                raise ValueError(f"Unbound actor callback {program} on {row['index']}")
            callbacks += 1
        if source.get("classname") == "target_scriptrunner":
            if not any(e.get("function") == f"jk3::icarus_runner_{row['index']}" for e in row["converted"]):
                raise ValueError(f"Unbound runner {row['index']}")
            runners += 1
        if row["index"] in (35, 38, 43, 57, 58, 191, 192, 193, 194, 195, 196, 200, 201, 318):
            if not row["converted"]:
                raise ValueError(f"Missing dependency {row['index']}")
    targets = {t.lower() for t in re.findall(r'useNamedTarget\( "([^"]+)"', script)}
    if targets - aliases or runners != 16:
        raise ValueError((targets - aliases, runners))
    print(runners, "runners,", callbacks, "actor callbacks,", len(targets), "named USE targets resolved", flush=True)


def check_ceremony(maps):
    if len({compiled_geometry_crc(maps / f"academy1.{ext}") for ext in ("proc", "cm", "aas32")}) != 1:
        raise ValueError("Academy ceremony navigation and geometry differ")
    script = (maps / "academy1.script").read_text(encoding="ascii")
    functions = Counter(re.findall(r"^void (\w+)\( entity owner \)", script, re.M))
    rows = map_dependencies("academy1", maps, scene_entities("academy1", maps))
    bound = Counter()
    for row in rows:
        source = row["source"]
        entities = row["converted"]
        if source.get("classname") == "info_player_start":
            if [e.get("spawn_target") for e in entities] != [source["target"]]:
                raise ValueError("Missing ceremony start target")
            bound["start"] += 1
        if source.get("spawnscript"):
            field, role = "spawn_function", "spawn"
        elif source.get("classname") == "target_scriptrunner":
            field, role = "function", "runner"
        else:
            continue
        name = f"icarus_{role}_{row['index']}"
        if [e[field] for e in entities if field in e] != ["jk3::" + name] or functions[name] != 1:
            raise ValueError(f"Unresolved ceremony callback {name}")
        bound[role] += 1
    if bound != {"start": 1, "spawn": 21, "runner": 2} or functions["icarus_skip_runner_45"] != 1:
        raise ValueError(f"Incomplete ceremony entry points {bound}")
    game = maps.parents[1]
    definitions = (game / "def/jk3_academy1_cast.def").read_text(encoding="utf-8")
    profiles = Counter(re.findall(r"^entityDef\s+(\w+)", definitions, re.M))
    actors = re.findall(r'^"def_spawn_actor" "([^"]+)"', (maps / "academy1.map").read_text(encoding="utf-8"), re.M)
    if len(actors) != bound["spawn"] or any(profiles[name] != 1 for name in actors):
        raise ValueError(f"Unresolved Academy ceremony cast: {Counter(actors)}")
    captions = (game / "lipsync/jk3_academy1_captions.lipsync").read_text(encoding="ascii")
    cues = re.findall(r'lipSync sound/jk3/academy1_cue_(\d+)\s*\{\s*text "(#str_\d+)"', captions)
    if sorted(int(i) for i, _ in cues) != list(range(15)) or len({key for _, key in cues}) != 15:
        raise ValueError(f"Incomplete ceremony captions {cues}")
    for i, _ in cues:
        shader = (game / f"sound/jk3_academy1_cue_{i}.sndshd").read_text()
        samples = re.findall(r"^\s*(sound/jk3/chars/[\w./-]+\.wav)\s*$", shader, re.M)
        if (not re.search(rf"^sound/jk3/academy1_cue_{i}\s*\{{", shader, re.M) or len(samples) != 1
                or ".." in samples[0] or (game / samples[0]).stat().st_size <= 44):
            raise ValueError(f"Missing or empty ceremony audio {i}")
    for language in ("english", "french", "german", "spanish"):
        localized = (game / f"strings/{language}_jk3_academy1.lang").read_text(encoding="utf-8-sig")
        keys = Counter(re.findall(r'^"(#str_\d+)"\s+".+"$', localized, re.M))
        if any(keys[key] != 1 for _, key in cues):
            raise ValueError(f"Missing or duplicate {language} ceremony captions")
    print("Ceremony start, 21 cast callbacks, both runners, skip and 60 captions resolved", flush=True)


def inspect(*actors):
    return ["testMission " + (f"q3_combat_actor_spawner_{a}_actor" if isinstance(a, int) else a) for a in actors]


def commands(mode):
    cmd = ["com_showFPS 1", "com_showLightCount 1", "developer 1", "d_ai 2", "d_animation 2", "d_force 2", "d_weapon 2",
           "com_skipLoadingContinue 1",
           "com_skipModVideos 1", "s_logSpeech 1"]
    if mode == "ceremony":
        return cmd + ["ai_debugActions *", "devmap jk3/academy1", "waitMsec 136000",
                          "echo YAVIN_SCRIPT_END", "quit", ""]
    if mode in ("chain", "encounter"):
        cmd += ["set g_saber single_1", "set g_saber2 " + ("none" if mode == "encounter" else "NULL")]
    cmd += ["devmap jk3/yavin1b", "waitMsec 3200", "god"]
    if mode == "pull":
        # Rosh protects teammates in combat. Remove the two opening enemies
        # before measuring the independent cancel and positive cast cases.
        return cmd + ["waitMsec 4500", "remove q3_combat_actor_spawner_194_actor",
                      "remove q3_combat_actor_spawner_195_actor", "setviewpos -90.5 -3204.1 378.8 7.7 -28.1 0",
                      "waitMsec 500", "ai_debugActions caster",
                      'spawn rosh_penin_noforce name caster origin "-205 -3204 298" angle 0 force_pull_level 1 look_for_enemies 0',
                      "wait 80", "testMission player1", "testMission call cancelCast configs/yavin_switch.script",
                      "wait 12", "testMission player1", "testMission call pull", "wait 24",
                      "testMission caster", "testMission player1", "echo YAVIN_SCRIPT_END", "quit", ""]
    if mode == "patrol":
        # Inside the patrol radius but behind the Howler, with no assigned enemy.
        return cmd + ["waitMsec 1000", "setviewpos 0 -3256 379 7 -28 0", "waitMsec 500",
                      "ai_debugActions scout", 'spawn academy_howler name scout origin "152 -3336 342" angle 330',
                      "waitMsec 5500", "testMission scout", "echo YAVIN_SCRIPT_END", "quit", ""]
    cmd += inspect(616, "q3_door_57", "q3_placed_model_58")
    cmd += ["testMission call inspectSwitch configs/yavin_switch.script"]
    cmd += ["waitMsec 29000"] + inspect(616, 194, 195)
    if mode == "crossing":
        # Place the companion at the approach only. The script owns the leap,
        # the wait for the crossing signal and all following navigation.
        cmd += ["ai_debugActions q3_combat_actor_spawner_616_actor", "testMission call approach",
                "wait 6", "trigger q3_runner_221", "waitMsec 8500"]
        cmd += inspect(616, "q3_usable_85", "q3_usable_89")
        cmd += ["setviewpos -1552 1624 570 30 90 0", "waitMsec 550", "openq4_testInput 1900 attack",
                "waitMsec 2000", "openq4_testInput 0", "waitMsec 2600", "testMission q3_mover_115",
                "setviewpos -1010 -2060 236 0 90 0", "trigger q3_runner_209"]
        for _ in range(5):
            cmd += ["waitMsec 4000"] + inspect(616)
        cmd += inspect("q3_usable_85", "q3_usable_89")
    if mode in ("puzzle", "chain"):
        cmd += ["trigger q3_runner_328", "waitMsec 4800"]
        for actor in (194, 195):
            cmd += [f"damage q3_combat_actor_spawner_{actor}_actor 1000", "waitMsec 500"]
        cmd += ["testMission q3_trigger_43", "setviewpos -1010 -2060 236 0 90 0", "waitMsec 2500"]
        cmd += inspect(616) + ["listEntities *cin_yavin1b*"]
        cmd += ["waitMsec 14500"] + inspect(616, 193, "q3_door_57", "q3_placed_model_58", "player1")
        cmd += ["testMission call inspectSwitch", "wait 6"]
    if mode in ("encounter", "chain"):
        cmd += ["ai_debugActions *", "setviewpos -1710 4600 785 0 0 0", "waitMsec 2400"]
        cmd += inspect(200, 201) + ["listEntities *cin_yavin1b*", "listEntities *cinematic_hand_prop*"]
        cmd += ["waitMsec 25800"] + inspect(616, 200, 201, "player1")
        for actor in (200, 201):
            cmd += [f"damage q3_combat_actor_spawner_{actor}_actor 1000", "waitMsec 500"]
        cmd += ["waitMsec 6500"] + inspect(196)
        cmd += ["damage q3_combat_actor_spawner_196_actor 1000"]
    if mode in ("outro", "skip"):
        cmd += ["trigger q3_runner_199"]
    if mode not in ("puzzle", "crossing"):
        cmd += ["ai_debugActions *", "waitMsec 5500", "listEntities *cin_yavin1b*"]
        if mode in ("skip", "encounter"):
            cmd += ["waitMsec 9500", 'testMission skipIf "scripts/yavin1/outro_skip.ibi"', "waitMsec 2500"]
        else:
            cmd += ["waitMsec 134000"]
        cmd += inspect("player1")
        if mode in ("chain", "outro"):
            cmd += ["ai_debugActions *", "waitMsec 136000"]
        else:
            cmd += ["waitMsec 5000", 'testMission skipIf "scripts/academy1/intro_skip.ibi"', "waitMsec 5000"]
    return cmd + ["echo YAVIN_SCRIPT_END", "quit", ""]


def verify(mode, log):
    if "YAVIN_SCRIPT_END" not in log or "ERROR:" in log:
        raise RuntimeError("Incomplete checkpoint run")
    if re.search(r"JKX_(NAVGOAL_|ACTOR_SET_UNSUPPORTED|VIEW_TARGET_INVALID)", log):
        raise RuntimeError("Script movement or actor operation failed")
    if mode == "pull":
        samples = re.findall(r"testMission: name=player1 .*?origin=\(([-.\d]+) ", log)
        if "testMission: name=player1 health=100 hidden=1" in log:
            raise RuntimeError("Cinematic still owns the player during the pull fixture")
        if len(samples) != 3 or samples[0] != samples[1] or float(samples[2]) >= float(samples[1]) - 1:
            raise RuntimeError(f"Unexpected position before, after cancel or after cast {samples}")
        if log.count("NPC_SCRIPT_THROW actor=caster pull=1 fake=0 rank=1 hit=player1") != 1 or len(re.findall(
                r"JEDI_THROW_VELOCITY .*actor=player1 pull=1 rank=1 ", log)) != 1:
            raise RuntimeError("Expected one rank-one cast and exactly one player impulse")
        return
    if mode == "patrol":
        first = re.search(r"HOWLER_ATTACK actor=scout clip=(\w+) distance=([\d.]+)", log)
        if not first or first[1] != "howl" or float(first[2]) != 0:
            raise RuntimeError("Howler missed its patrol acquisition attack")
        if log.count("HOWLER_HOWL actor=scout fx=1 sound=1") != 1:
            raise RuntimeError("Expected one sonic effect and voice request")
        return
    if mode in ("chain", "encounter") and re.search(
            r"Could not load trooper sight grid|unknown NPC voice profile 'cultist1'|Unknown joint .*duelist_cultist_saber_model", log):
        raise RuntimeError("Missing Yavin encounter dependencies")
    if mode not in ("puzzle", "crossing"):
        log, transition, ceremony = log.partition("Map: jk3/academy1")
        intro = ceremony.partition("Map: jk3/yavin2")[0]
        if re.search(r"cannot spawn 'cin_academy1_|JKX_SOURCE_AFFECT_EMPTY|JKX_CAMERA_\w+_INVALID", intro):
            raise RuntimeError("Missing Academy ceremony actor or camera binding")
        if not transition or not any(marker in ceremony for marker in (
            "campaign destination unavailable: jk3/yavin2", "Map: jk3/yavin2"
        )):
            raise RuntimeError("Missing Academy arrival or authored yavin2 request")
        player = re.search(r"^Academy character (jedi_\S+ .+)$", ceremony if mode == "ceremony" else log, re.M)
        cast = re.findall(r"^Academy character cin_academy1_(jedi_\S+ .+)$", ceremony, re.M)
        if not player or not cast or any(v != player[1] for v in cast):
            raise RuntimeError("Academy ceremony lost the selected character")
        if mode in ("ceremony", "chain", "outro"):
            cues = re.findall(r"^SOUND_SPEECH .*shader=sound/jk3/academy1_cue_(\d+)\b", ceremony, re.M)
            if list(map(int, cues)) != [10, 9, 8, 7, 2, 6, 5, 14, 4, 3, 1, 13, 0, 12, 11]:
                raise RuntimeError(f"Incorrect ceremony speech sequence {cues}")
            goals = re.findall(r"NPC_NAV_REACHED actor=jkxNPC_cin_academy1_(\w+)_\d+ goal=(\w+)", ceremony)
            expected = [("luke", "lukeNav1"), ("luke", "lukeNav2"), ("luke", "lukeNav7"),
                        ("trainer", "master2nav1"), ("master", "master1nav1"),
                        ("jaden", "exitNav3"), ("rosh", "exitNav1"), ("kyle", "exitNav2")]
            if Counter(goals) != Counter(expected):
                raise RuntimeError(f"Incomplete ceremony movement {goals}")
            if mode == "ceremony":
                return
        elif "testMission: skipped scripts/academy1/intro_skip.ibi" not in ceremony:
            raise RuntimeError("Missed the authored ceremony skip")
    if mode == "crossing":
        arrivals = re.findall(r"NPC_NAV_REACHED actor=q3_combat_actor_spawner_616_actor goal=(\w+)", log)
        if arrivals != ["afterland1", "roshJumpNav2", "roshLandNav2", "roshLandNav3"]:
            raise RuntimeError(f"Incomplete companion crossing {arrivals}")
        cut = log.index("JKX_DUELIST_HIT player1 q3_breakable_326")
        if not log.index("goal=afterland1") < cut < log.index("goal=roshJumpNav2"):
            raise RuntimeError("Unexpected crossing order")
        for brush in (85, 89):
            contents = re.findall(rf"testMission: name=q3_usable_{brush} .*contents=(\d+)", log)
            if contents != ["0", "1"]:
                raise RuntimeError(f"Incorrect stop brush {brush} states {contents}")
        return
    if mode in ("chain", "puzzle"):
        if re.findall(r"^YAVIN_SWITCH_FRAME (\d+)", log, re.M) != ["0", "4"]:
            raise RuntimeError("MD3 switch did not finish its frame range")
        doors = re.findall(r"testMission: name=q3_door_57 .*origin=\(([^)]+)\)", log)
        if doors != ["0 0 0", "0 0 120"] or "testMission: name=q3_combat_actor_spawner_193_actor " not in log:
            raise RuntimeError("Puzzle did not open the door and activate the next Howler")
    if mode in ("chain", "encounter"):
        if "JKX_CINEMATIC_PROP_" in log or "Saber selection rejected" in log:
            raise RuntimeError("Cinematic prop or player equipment unavailable")
        if not re.search(r"cinematic_hand_prop\s+idAnimatedEntity", log) or not re.search(
                r"jkxNPC_cin_yavin1b_jaden_\d+: move .*torso BOTH_CIN_1\b", log):
            raise RuntimeError("Missing Jaden's ambush hilt or first animation")
        for marker in ("testMission: name=q3_combat_actor_spawner_200_actor ",
                       "testMission: name=q3_combat_actor_spawner_201_actor ",
                       "jkxNPC_cin_yavin1b_rosh_", "jkxNPC_cin_yavin1b_jaden_", "BOTH_CIN_4 BOTH_CIN_4",
                       "testMission: name=q3_combat_actor_spawner_196_actor "):
            if marker not in log:
                raise RuntimeError(f"Encounter evidence absent {marker}")
    if mode in ("chain", "outro"):
        beams = re.findall(r"JKX_SCEPTER_BEAM actor=(\S+) duration=(\d+)", log)
        if len(beams) != 1 or "cin_yavin1b_tavion_scepter" not in beams[0][0] or beams[0][1] != "22500":
            raise RuntimeError(f"Expected one timed cinematic staff beam, observed {beams}")
        shots = re.findall(r"^camera (\d+)\b", log, re.M)
        if shots[-22:] != [str(i) for i in range(1, 23)]:
            raise RuntimeError(f"Incomplete outro camera sequence {shots}")
    player = re.search(r"^Academy character (jedi_\S+ .+)$", log, re.M)
    doubles = re.findall(r"^Academy character cin_yavin1b_(jedi_\S+ .+)$", log, re.M)
    if not player or not doubles or any(v != player[1] for v in doubles):
        raise RuntimeError("Cinematic model, skin, voice or tint differs from the player")
    if mode in ("skip", "encounter") and "testMission: skipped scripts/yavin1/outro_skip.ibi" not in log:
        raise RuntimeError("Missed the authored outro skip")
    if mode != "puzzle" and not re.search(
        r"NPC_NAV_REACHED actor=jkxNPC_cin_yavin1b_jaden_\d+ goal=xtra_jaden_nav1", log
    ):
        raise RuntimeError("Background Jaden did not walk to the outro marker")
    if mode != "puzzle" and "jkxNPC_cin_yavin1b_kyle_" not in log:
        raise RuntimeError("Missing cinematic Kyle")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--delay-landing", action="store_true",
                        help="Temporarily put the post-jump marker out of reach in the crossing test")
    parser.add_argument("--q4", type=Path)
    parser.add_argument("--mode", choices=("bindings", "pull", "patrol", "crossing", "puzzle", "encounter", "outro", "skip", "chain", "ceremony"), default="bindings")
    args = parser.parse_args()
    if args.delay_landing and args.mode != "crossing":
        parser.error("--delay-landing requires --mode crossing")
    check_bindings(RUNTIME / "jkx/maps/jk3")
    check_ceremony(RUNTIME / "jkx/maps/jk3")
    if args.mode == "bindings":
        return
    if not args.q4:
        parser.error("--q4 required for runtime checks")
    label = "yavin-check-" + args.mode + ("-retry" if args.delay_landing else "")
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    unit = cfg.with_name("yavin_switch.script")
    if unit.exists() or unit.is_symlink() or cfg.exists() or cfg.is_symlink():
        raise FileExistsError(cfg)
    try:
        delay = """
    entity marker = sys.getEntity("q3_navgoal_90");
    vector goal = marker.getOrigin();
    marker.setOrigin(goal + '0 0 2048');
    sys.wait(4);
    marker.setOrigin(goal);
    sys.println("YAVIN_LANDING_AVAILABLE");
""" if args.delay_landing else ""
        crossing = """void approach() {
    entity actor = sys.getEntity("q3_combat_actor_spawner_616_actor");
    entity roshTakeoffMarker = sys.getEntity("q3_navgoal_220");
    actor.setOrigin(roshTakeoffMarker.getOrigin());
""" + delay + """
}
""" if args.mode == "crossing" else ""
        if args.mode == "pull":
            crossing = """void cancelCast() {
    entity caster = sys.getEntity("caster");
    caster.jkxSetActor("SET_FORCE_PULL", 1);
    caster.jkxSetActor("SET_FORCE_PULL", 0);
}
void pull() {
    entity caster = sys.getEntity("caster");
    caster.setAngles('0 0 0');
    caster.jkxSetActor("SET_FORCE_PULL", 1);
}
"""
        unit.write_text(crossing + """void inspectSwitch() {
    entity lever = sys.getEntity("q3_placed_model_58");
    sys.println("YAVIN_SWITCH_FRAME " + lever.getShaderParm(8));
}
""", encoding="ascii")
        cfg.write_text("\n".join(commands(args.mode)), encoding="ascii")
        (PROFILE / f"{label}-process.log").unlink(missing_ok=True)
        command = ["+exec", "configs/" + cfg.name]
        if args.mode == "ceremony":
            command = ["+set", "in_mouse", "0", "+set", "in_joystick", "0", "+set", "r_screen", "1",
                       "+set", "r_mode", "-1", "+set", "r_windowWidth", "1280", "+set", "r_windowHeight", "720", *command]
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, args.q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, command,
                         780, cinematics=args.mode != "pull", visible=args.mode != "ceremony",
                         render_api="vulkan" if args.delay_landing or args.mode in ("patrol", "pull", "puzzle", "ceremony") else "gl")
        print(PROFILE / f"jkx/logs/{label}.log")
        verify(args.mode, log)
        if args.delay_landing:
            route = "actor=q3_combat_actor_spawner_616_actor goal=q3_navgoal_90"
            events = ["NPC_NAV_WAIT " + route, "YAVIN_LANDING_AVAILABLE", "NPC_NAV_RESUME " + route,
                      "NPC_NAV_REACHED actor=q3_combat_actor_spawner_616_actor goal=afterland1"]
            if any(log.count(e) != 1 for e in events) or sorted(events, key=log.index) != events:
                raise RuntimeError("The original post-jump task did not wait and resume exactly once")
    finally:
        cfg.unlink(missing_ok=True)
        unit.unlink(missing_ok=True)


if __name__ == "__main__":
    main()
