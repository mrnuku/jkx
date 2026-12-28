# Copyright (C) 2026 JKX
"""Probe shared SP roll admission through native input, dynamic obstacles and live enemies."""
import argparse
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


def run(q4, title):
    academy = title == "jk3"
    label = "roll_" + title
    x, y, z = (294, -4843, 900) if academy else (800, -1220, -30)
    game = PROFILE / "jkx"
    commands = ["com_showFPS 1", "com_showLightCount 1", "developer 1", "d_animation 2", "com_skipLoadingContinue 1",
                "g_showFrameCmds 1"]
    if academy:
        commands += ["devmap jk3/yavin1b", "waitMsec 9500",
                     f'spawn func_static name pad angle 0 origin "{x} {y} {z}" mins "-400 -400 -10" maxs "400 450 0" solid 1']
    else:
        commands += ["devmap jk2/pit", "waitMsec 700", "remove tavion"]
    commands += ["god", "notarget", "pm_thirdPerson 1", "waitMsec 1200"]
    script = f"""void rollOrigin() {{
    $player1.setOrigin('{x} {y} {z + 2}');
    $player1.setViewAngles('0 90 0');
    $player1.setKey("force_jump_level", "3");
    $player1.setKey("forcePower", "100");
    $player1.setLinearVelocity('0 0 0');
}}
"""
    cases = {}
    for case, obstacle, accepted in (
            ("clear", None, True), ("solid", "func_static solid 1", False),
            ("glass", "func_static solid 1 breakable_glass 1", True),
            ("locked", "func_door locked 2", False), ("manual", "func_door no_touch 1", False),
            ("auto", "func_door", True), ("combat", "func_static solid 1", True),
            ("removed", "func_static solid 1", False)):
        cases[case] = accepted
        load = " configs/roll_probe.script" if case == "clear" else ""
        commands += [f"echo BEGIN_{case}", "openq4_testInput 0", "testMission call rollOrigin" + load, "waitMsec 360"]
        if obstacle:
            commands.append(f'spawn {obstacle} name roll_barrier angle 0 origin "{x} {y + 175} {z + 42}" '
                            'mins "-110 -6 -42" maxs "110 6 42"')
            commands.extend(["wait 3", "testMission roll_barrier"])
            if obstacle.startswith("func_door"):
                commands.append("testDoor roll_barrier")
        if case == "combat":
            enemy = "academy_reborn" if academy else "reborn"
            commands += [f'spawn {enemy} name opponent team 1 origin "{x + 80} {y + 80} {z + 4}" angle 180',
                         "waitMsec 1150", "testMission opponent"]
        commands += ["waitMsec 200", "openq4_testInput 410 run forward 127", "waitMsec 350", "testMission player1",
                     "openq4_testInput 200 run forward 127 crouch", "waitMsec 155", "testMission player1",
                     "openq4_testInput 0", "waitMsec 1250", "testMission player1"]
        if obstacle:
            commands.append("remove roll_barrier")
        if case == "combat":
            commands.append("remove opponent")
        commands += [f"echo END_{case}", "waitMsec 160"]
    cases["landing"] = True
    commands += ["echo BEGIN_landing", "testMission call rollOrigin", "waitMsec 500",
                 "openq4_testInput 270 jump", "waitMsec 245", "openq4_testInput 135", "waitMsec 110",
                 "testMission player1", "openq4_testInput 975 crouch forward 127", "waitMsec 950",
                 "testMission player1", "openq4_testInput 0", "waitMsec 1350", "testMission player1",
                 "echo END_landing", "quit"]
    cfg = game / "configs" / (label + ".cfg")
    setup = game / "configs/roll_probe.script"
    with setup.open("x", encoding="ascii") as output:
        output.write(script)
    try:
        with cfg.open("x", encoding="ascii") as output:
            output.write("\n".join(commands) + "\n")
        try:
            (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
            log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(), PROFILE,
                             ROOT / ".tmp/jkx/runtime-cache", label, ["+exec", "configs/" + cfg.name], 240, visible=True)
        finally:
            cfg.unlink()
    finally:
        setup.unlink()
    failures = []
    for case, accepted in cases.items():
        match = re.search(rf"^BEGIN_{case}\s+(.*?)^END_{case}\s", log, re.M | re.S)
        if not match:
            raise AssertionError(f"Missing {title} {case} trace")
        segment = match[1]
        cues = re.findall(r"^JKX_ROLL_EVENT actor=player1 voice=(\S+) body=(\S+)", segment, re.M)
        expected = (("snd_jk3frame_0_jump1", "jk3/anim/player/roll1") if academy else
                    ("jk2/movement/kyle_jump1", "jk2/anim/0/player/roll1_0_0"))
        if cues != ([expected] if accepted else []):
            failures.append((case, "roll cues", cues))
        poses = re.findall(r"testMissionAnim: name=player1 .*?legsClip=(\w+) torsoClip=(\w+)", segment)
        print(title, case, poses)
        if case not in ("clear", "landing") and not re.search(
                r"testMission: name=roll_barrier health=.*?hidden=0 contents=[1-9]", segment):
            raise AssertionError(f"Missing {title} {case} obstacle")
        if case == "combat" and not re.search(r"testMission: name=opponent health=[1-9]", segment):
            raise AssertionError(f"Missing {title} opponent")
        if (len(poses) != 3 or (case != "landing" and not poses[0][0].startswith("BOTH_RUN"))
                or (case == "landing" and "JUMP" not in poses[0][0])
                or (not accepted and not poses[1][0].startswith("BOTH_CROUCH"))
                or (poses[1] == ("BOTH_ROLL_F", "BOTH_ROLL_F")) != accepted or "BOTH_ROLL_F" in poses[-1]):
            failures.append(case)
    return failures


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--title", choices=("jk2", "jk3"))
    args = parser.parse_args()
    errors = [(title, case) for title in ([args.title] if args.title else ("jk2", "jk3"))
              for case in run(args.q4, title)]
    if errors:
        raise AssertionError(errors)
