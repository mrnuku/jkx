# Copyright (C) 2026 JKX
"""Run the authored Academy opening through the mission transition in the staged client."""
import argparse
from pathlib import Path
import re

from jkx_yavin_scripts import MOVIES
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


def opening_speech(log):
    # Identify a shared Jaden performance by its authored cue in this scene.
    dialogue = {}
    if "shader=sound/jk3/chars/jaden_fmle/" in log:
        script = (RUNTIME / "jkx/maps/jk3/yavin1.script").read_text()
        for cue, ref in re.findall(r"^// ICARUS sample sound/jk3/yavin1_cue_(\d+) (01jak\d+)", script, re.I | re.M):
            dialogue[f"sound/jk3/chars/jaden_fmle/{ref.lower()}"] = cue
    # The speech clock includes loading time. Sample the preceding game tick
    # instead, allowing for the focus logger's quarter-second interval.
    tick = None
    for line in log.splitlines():
        if match := re.match(r"CIN_DOF t=(\d+)", line):
            tick = int(match[1])
        if match := re.match(r"SOUND_SPEECH .*?shader=(\S+) ", line):
            primary = re.fullmatch(r"sound/jk3/yavin1_cue_(\d+)", match[1])
            cue = primary[1] if primary else dialogue.get(match[1])
            if cue:
                transcript = re.search(r" transcript=(\S+)", line)
                yield cue, tick, transcript[1] if transcript else None


def check_transport_timing(log):
    starts = {}
    for cue, tick, _ in opening_speech(log):
        starts.setdefault(int(cue), tick)
    for cue, target in ((22, 2000), (10, 10500), (18, 26250)):
        if starts.get(cue) is None or abs(starts[cue] - target) > 1000:
            raise RuntimeError(f"Unexpected transport start time for cue {cue}: {starts.get(cue)} ms")
    print("Transport game times", {cue: starts[cue] for cue in (22, 10, 18)})


def check_transport_entities(log):
    expected = {"q3_door_80": (0, 0, 0), "q3_door_81": (72, 0, 0),
                "q3_placed_model_13": (3860, -11, -48), "q3_placed_model_82": (3896, 0, -64)}
    for entity, position in expected.items():
        rows = re.findall(rf"^testMission: name={entity} .*hidden=0 .*origin=\(([^)]+)\)", log, re.M)
        if len(rows) != 2:
            raise RuntimeError(f"Missing transport entity {entity}")
        for row in rows:
            if any(abs(float(v) - ref) > 0.25 for v, ref in zip(row.split(), position, strict=True)):
                raise RuntimeError(f"Unexpected transport position for {entity}: {row}")
        print(entity, rows)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--mode", choices=("skip", "dialogue", "full", "kejim", "transport"), default="skip")
    parser.add_argument("--inspect", action="store_true", help="Log actor focus, speech routing and take scripted shot samples")
    parser.add_argument("--route", choices=("intro_skip", "intro_skip_b", "intro2_skip"),
                        help="Request a skip through the active retail callback, with movies disabled")
    parser.add_argument("--language", type=str.lower, help="Override sys_lang in the isolated process")
    parser.add_argument("--character", action="store_true", help="Change character defaults during an authored skip")
    args = parser.parse_args()
    if args.character and not args.route:
        parser.error("--character requires an authored --route")
    if args.mode == "transport":
        args.inspect = True
    if args.route and args.mode != "skip":
        parser.error("--route requires skip mode")
    label = "yavin-opening-" + (args.route or args.mode)
    launch = ["+set", "sys_lang", args.language or "english"]
    if args.language:
        if not re.fullmatch("[a-z]+", args.language):
            parser.error("Expected a language name")
        label += "-" + args.language
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    commands = ["com_showFPS 1", "com_showLightCount 1", "developer 1", "d_animation 3", "com_skipLoadingContinue 1",
                "com_skipModVideos " + ("0" if args.mode == "full" else "1"),
                "devmap jk3/yavin1"]
    if args.mode == "kejim":
        commands[-1] = "devmap jk2/kejim_post"
    if args.inspect or args.mode == "kejim":
        commands[0:0] = ["s_logSpeech 1", "ui_subtitles 1", "g_cinematicDofDebug 1"]
    if args.character:
        commands[-1:-1] = ["set g_char_model jedi_rm", "set g_char_skin_head head_c1",
                           "set g_char_skin_torso torso_g1", "set g_char_skin_legs lower_e1"]
        commands += ["wait 2", "set g_char_model jedi_zf", "echo CHANGED_DEFAULT"]
    if args.route:
        target = f"scripts/yavin1/{args.route}.ibi"
        for half in range(20 if args.route == "intro_skip" else 156):
            commands += ["waitMsec 500", f'testMission skipIf "{target}"']
            if args.inspect and half == 47:
                commands += ["testMission q3_placed_model_13", "testMission q3_placed_model_82"]
            if args.inspect and half + 1 in (10, 48, 62, 80, 98, 116, 121):
                commands.append(f'screenshot "screenshots/{label}-{(half+1)*500}.png"')
    if args.mode == "transport":
        for half in range(80):
            commands.append("waitMsec 500")
            if half in (17, 47):
                commands += ["testMission q3_door_80", "testMission q3_door_81",
                             "testMission q3_placed_model_13", "testMission q3_placed_model_82"]
            if half + 1 in (10, 19, 21, 28, 48, 80):
                commands.append(f'screenshot "screenshots/{label}-{(half+1)*500}.png"')
    for tick in range({"transport": 0, "skip": 4, "dialogue": 36, "full": 60, "kejim": 10}[args.mode]):
        commands += ["waitMsec 5000", "testMission player1"]
        seconds = (tick + 1) * 5
        if args.inspect and not args.route and seconds in (5, 15, 25, 30, 40, 50, 60, 70, 80, 85, 90, 95, 100, 110, 125):
            commands.append(f'screenshot "screenshots/{label}-{seconds}.png"')
    if args.mode not in ("kejim", "transport"):
        commands.append("testMission q3_combat_actor_spawner_616_actor")
    commands.append("echo OPENING_END")
    probe = None
    if args.mode in ("kejim", "transport"):
        cue = "jk2/kejim_post_cue_2" if args.mode == "kejim" else "jk3/yavin1_cue_22"
        if args.mode == "kejim":
            script = (RUNTIME / "jkx/maps/jk2/kejim_post.script").read_text(encoding="utf-8")
            joined = re.search(
                r'float (jkxCue\d+) = owner\.jkxVoice\( "sound/jk2/kejim_post_cue_106", 0 \);\s+'
                r'if \( !jkxWaitVoice \) \{ return \1; \}\s+'
                r'while \( !!owner && owner\.jkxVoicePlaying\( \1 \) \) \{ sys\.waitFrame\(\); \}', script)
            direct = 'owner.jkxVoice( "sound/jk2/kejim_post_cue_105", 0 );'
            if direct not in script or not joined:
                raise RuntimeError("Refresh Kejim Post script. Expected direct speech and joined voice tokens.")
        probe = cfg.with_name("check_speech.script")
        commands += ["timescale 1", "wait 10", f"testMission call checkSpeech configs/{probe.name}",
                     "wait 10", "timescale 2", "wait 10", "testMission call checkSpeech", "wait 10", "timescale 1"]
    commands += ["quit", ""]
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands))
    try:
        if probe:
            with probe.open("x", encoding="ascii") as output:
                output.write('void checkSpeech() { entity actor = sys.getEntity("player1"); '
                             f'float seconds = actor.startSoundShader("sound/{cue}", 1); '
                             'sys.println("VOICE_PROBE " + seconds); }\n')
        (PROFILE / f"{label}-process.log").unlink(missing_ok=True)
        try:
            log = native_run(RUNTIME / "jkx.exe", RUNTIME, args.q4.resolve(strict=True),
                             PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, launch + ["+exec", "configs/" + cfg.name],
                             720, cinematics=bool(args.route) or args.mode != "skip", visible=True, render_api="vulkan")
        finally:
            if probe:
                probe.unlink(missing_ok=True)
    finally:
        cfg.unlink(missing_ok=True)
    if probe:
        log, _, tail = log.partition("OPENING_END")
        lengths = [float(v) for v in re.findall(r"^VOICE_PROBE ([\d.]+)", tail, re.M)]
        if len(lengths) != 2 or lengths[0] <= 0 or lengths[1] != 0 or "ERROR:" in tail:
            raise RuntimeError(f"Expected normal and skipped voice durations, got {lengths}")
        print("Voice seconds at 1x and 2x", lengths)
        log += "OPENING_END"
    maps = re.findall(r"^Map: (\S+)", log, re.M)
    movies = re.findall(r"JKX_VIDEO_(?:START|SKIPPED) name=(\w+)", log)
    failed = sorted(set(re.findall(r"JKX actor spawner '([^']+)' cannot spawn", log)))
    print(PROFILE / f"jkx/logs/{label}.log", maps, movies, failed)
    if args.character:
        first, follow = log.split("Map: jk3/yavin1b", 1)
        assert "CHANGED_DEFAULT" in first
        for scene, cinematic in ((first, "cin_jedi_rm_model"), (follow, "cin_yavin1b_jedi_rm_model")):
            for role in ("jedi_rm_model", cinematic):
                assert f"Academy character {role} jk3/jedi_rm/head_c1_torso_g1_lower_e1 voice=jaden_male" in scene, role
    if args.inspect:
        speech = [(cue, result) for cue, _, result in opening_speech(log) if result]
        faces = set(re.findall(r"^JKX_FACE (\S+) [1-4] ", log, re.M))
        print("Voice cues", speech, "Mouth activity", sorted(faces))
        if args.mode == "dialogue":
            check_transport_timing(log)
            declarations = (RUNTIME / "jkx/lipsync/jk3_yavin1_captions.lipsync").read_text()
            expected = re.findall(r"^lipSync sound/jk3/yavin1_cue_(\d+)", declarations, re.M)
            spoken = [cue for cue, result in speech if result == "text"]
            if len(expected) != 19 or sorted(expected) != sorted(spoken):
                raise RuntimeError(f"Opening dialogue does not match the captioned cues: {spoken}")
            for role in ("cin_rebel", "cin_rosh", "cin_jaden", "cin_luke"):
                if not any(role in face for face in faces):
                    raise RuntimeError(f"No mouth activity on {role}")
            if "usage: screenshot" in log:
                raise RuntimeError("Cinematic capture command rejected")
    if args.mode == "kejim":
        voices = re.findall(r"^SOUND_SPEECH .*?shader=sound/jk2/kejim_post_cue_(\d+)", log, re.M)
        print("Kejim opening cues", voices)
        if maps != ["jk2/kejim_post"] or "OPENING_END" not in log or "ERROR:" in log or len(voices) != 9:
            raise RuntimeError("Review Kejim opening")
        return
    if args.mode == "transport":
        check_transport_timing(log)
        if maps != ["jk3/yavin1"] or "OPENING_END" not in log or failed or "ERROR:" in log:
            raise RuntimeError("Review transport initialization")
        check_transport_entities(log)
        return
    if args.route and log.count(f"testMission: skipped {target}") != 1:
        raise RuntimeError(f"Missed authored skip window {target}")
    if maps != ["jk3/yavin1", "jk3/yavin1b"] or "OPENING_END" not in log:
        raise RuntimeError("The opening did not complete through the map exit")
    if "testMission: name=q3_combat_actor_spawner_616_actor health=100" not in log:
        raise RuntimeError("Missing playable companion on arrival")
    if args.mode != "skip" and movies != list(MOVIES):
        raise RuntimeError("Movie requests are missing or out of order")
    if args.mode == "full" and re.findall(r"JKX_VIDEO_STOP name=(\w+) reason=complete ", log) != list(MOVIES):
        raise RuntimeError("Incomplete movie playback")
    if "JKX_CINEMATIC_PROP_" in log or "JKX_ACTOR_SET_UNSUPPORTED" in log:
        raise RuntimeError("Cinematic prop or actor request rejected")
    if re.search(r"JKX_SOURCE_(?:AFFECT|REMOVE)_EMPTY[^\n]*'jedi_student\d+'", log):
        raise RuntimeError("Missing student during the opening or cast cleanup")
    if failed or "ERROR:" in log or "JKX exit cannot" in log:
        raise RuntimeError("Review cast and mission diagnostics")


if __name__ == "__main__":
    main()
