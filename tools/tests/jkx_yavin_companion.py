# Copyright (C) 2026 JKX
"""Exercise the actual Academy companion spawner, script state and restoration in the staged map."""
import argparse
from contextlib import ExitStack, nullcontext
from math import isclose
import os
from pathlib import Path
import re
import sys
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_yavin import PROFILE, RUNTIME, native_run
from jkx_setup_recipes import staged_catalog

ACTOR = "q3_combat_actor_spawner_616_actor"
UNIT = """
void inspectCompanion() {
    entity actor = sys.getEntity("q3_combat_actor_spawner_616_actor");
    if ( actor == $null_entity ) { return; }
    sys.println("ROSH_STATE " + actor.getKey("source_targetname") + " " + actor.getKey("weapon_attack")
                + " " + actor.getKey("force_pull_level") + " " + actor.getKey("no_impact_damage"));
}
void inspectHowlers() {
    entity counter = sys.getEntity("q3_relay_38");
    entity puzzle = sys.getEntity("q3_trigger_43");
    entity howler = sys.getEntity("q3_combat_actor_spawner_194_actor");
    sys.println("HOWLER_GATE " + counter.getKey("counter_remaining") + " " + puzzle.getKey("inactive")
                + " attack=" + howler.getKey("howlerAttack"));
}
"""


def check_howler_assets(packs):
    def asset(name, *, size=False):
        if packs:
            for archive in packs:
                try:
                    entry = archive.getinfo(name)
                except KeyError:
                    continue
                return entry.file_size if size else archive.read(entry).decode("utf-8")
            raise FileNotFoundError(f"Missing installed asset {name}")
        path = RUNTIME / "jkx" / name
        return path.stat().st_size if size else path.read_text(encoding="utf-8")

    cast = asset("def/jk3_yavin1b_cast.def")
    model = re.search(r"\bmodel\s+y1b_howler_model\s*\{((?:[^{}]|\{[^{}]*\})*)\}", cast)
    if not model or not re.search(r"\boffset\s*\(\s*0\s+0\s+24\s*\)", model[1]):
        raise ValueError("Howler model must place Academy's actor origin 24 units above the Q4 hull floor")
    sound = asset("sound/jk3_howler.sndshd")
    samples = re.findall(r"^sound/\S+\.wav$", sound, re.M)
    if (len(samples) != 39 or len(set(samples)) != 39
            or any(not re.fullmatch(r"sound/jk3/chars/howler/(?:misc/)?\w+\.wav", sample)
                   or asset(sample, size=True) <= 44 for sample in samples)):
        raise ValueError("Incomplete Howler sound bank")
    events = re.findall(r"frame \d+ sound_body (jk3/howler/\w+)", cast)
    if len(events) != 24 or not set(events).issubset(sound.splitlines()):
        raise ValueError("Missing or unresolved Howler animation sounds")
    for clip, expected in {
        "BOTH_WALKBACK1": [(6, "howler_step"), (9, "howler_step"), (14, "howler_step"), (1, "howler_step")],
        "BOTH_LAND1": [(7, "howler_step"), (10, "howler_step"), (11, "howler_step")],
        "BOTH_ATTACK3": [(3, "prespit"), (18, "spit")],
        "BOTH_STAND6": [(71, "tongue")],
    }.items():
        binding = re.search(rf"^anim {clip} (\S+)\n\{{([^}}]+)\}}", model[1], re.M)
        if not binding or not asset(binding[1], size=True):
            raise ValueError(f"Missing Howler animation {clip}")
        cues = re.findall(r"frame (\d+) sound_body jk3/howler/(\w+)", binding[2])
        if [(int(frame), key) for frame, key in cues] != expected:
            raise ValueError(f"Incorrect Howler {clip} sounds {cues}")
    effect = asset("effects/jk3/howler/sonic.fx")
    if not all(f'"jk3/env/{image}"' in effect for image in ("gcircle", "spikeb")):
        raise ValueError("Missing Howler shockwave or spike layer")


def check_howler_deaths(log):
    deaths = re.findall(r"JKX_RAGDOLL_FINAL_FRAME name=q3_combat_actor_spawner_(194|195)_actor "
                        r"clip=death frame=27 joints=62 position_error=([\d.]+) axis_error=([\d.]+)", log)
    if sorted(actor for actor, _, _ in deaths) != ["194", "195"]:
        raise RuntimeError("Both Howlers must hand off the final death pose to physics exactly once")
    if any(float(position) > 0.01 or float(axis) > 0.001 for _, position, axis in deaths):
        raise RuntimeError(f"Howler joint moved during ragdoll handoff: {deaths}")
    # Attack selection is random. Check the effect only if the wind-up completed.
    for line in log.splitlines():
        if line.startswith("HOWLER_HOWL ") and not re.search(r"fx=1 sound=1 length=[1-9]\d*", line):
            raise RuntimeError(line)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--installed-profile", type=Path, help="Isolated profile containing setup/content/jkx")
    parser.add_argument("--exercise", action="store_true", help="Observe the automatic help sequence")
    parser.add_argument("--howlers", action="store_true", help="Check first tree, autonomous pursuit and death targets")
    parser.add_argument("--trees", choices=("runner", "saber"), help="Trigger runners or attack the damage brushes")
    parser.add_argument("--direct-fire", action="store_true", help="Check cinematic Bryar shots without a torso action")
    args = parser.parse_args()
    if args.direct_fire and (args.howlers or args.trees or args.exercise):
        parser.error("Run direct fire in a separate session")
    profile, cache = PROFILE, ROOT / ".tmp/jkx/runtime-cache"
    if args.installed_profile:
        profile = args.installed_profile.resolve(strict=True)
        cache = profile / "setup/content"
        if not profile.is_relative_to((ROOT / ".tmp").resolve()) or not (cache / "jkx/maps_jk3.pk4").is_file():
            parser.error("Use an isolated .tmp test profile with the Academy campaign installed")
    unit = profile / "jkx/configs/check_rosh.script"
    if not unit.resolve().is_relative_to(profile.resolve()):
        parser.error("Test script must remain in the isolated profile")
    unit.parent.mkdir(parents=True, exist_ok=True)
    cfg = unit.with_suffix(".cfg")
    if unit.exists() or cfg.exists():
        raise FileExistsError(unit)
    commands = ["developer 1; d_ai 2; d_animation 3; d_weapon 2; d_physics 3; com_showFPS 1; com_showLightCount 1",
                "com_skipLoadingContinue 1; com_loadingContinueAutoAdvance 1", "devmap jk3/yavin1b", "waitMsec 3200",
                "testMission " + ACTOR, "testMission call inspectCompanion configs/check_rosh.script",
                "wait 15", "saveGame rosh_check", "wait 30", "loadGame rosh_check", "waitMsec 2000",
                "testMission " + ACTOR, "testMission call inspectCompanion", "wait 15"]
    if args.howlers:
        with ExitStack() as stack:
            packs = []
            if args.installed_profile:
                packs = [stack.enter_context(ZipFile(path)) for path in (cache / "jkx").glob("assets_jk[3x]*.pk4")]
                if not packs:
                    parser.error("Missing installed Academy asset packs")
            check_howler_assets(packs)
        inspect = "testMission call inspectHowlers"
        actor = "q3_combat_actor_spawner_194_actor"
        commands = commands[:3] + [
            "ai_debugActions " + actor, "waitMsec 32000", inspect + " configs/check_rosh.script", "testMission " + actor,
            "setviewpos 1182 -3648 315 47 180 0", "waitMsec 550", "openq4_testInput 1900 attack",
            "waitMsec 2000", "openq4_testInput 0", "testMission q3_breakable_329",
            # Finish the tree swing and extinguish the blade before moving
            # into melee range. Even idle saber contact can hurt a Howler.
            "waitMsec 1200", "openq4_testInput 80 impulse 2", "waitMsec 900",
            "setviewpos -90.5 -3204.1 378.8 7.7 -28.1 0", "waitMsec 600", "testMission player1",
            "waitMsec 8300", "testMission " + actor, "testMission player1",
            # Script calls run next frame. Finish each sample before changing health or quitting.
            inspect, "wait 10", "waitMsec 10500", "testMission player1", "testMission " + actor,
            "damage q3_combat_actor_spawner_195_actor 500", "waitMsec 500", inspect, "wait 10",
            "damage " + actor + " 500", "waitMsec 2400", inspect, "wait 10",
        ]
    elif args.exercise or args.trees:
        # The authored player trigger starts roshhelp. Firing the runner a second time hides regressions.
        commands = commands[:3] + ["waitMsec 3200", "testMission " + ACTOR, "waitMsec 10400",
                                  "testMission " + ACTOR, "waitMsec 18600", "testMission " + ACTOR]
    if args.trees:
        commands += [f"testMission q3_fx_{i}" for i in (570, 618, 10, 591)]
        path = "testMission path " + ACTOR + " q3_navgoal_100"
        for runner, tree, brush, viewpoint in ((328, 327, 329, "1182 -3648 315 47 180 0"),
                                               (325, 115, 326, "-1552 1624 570 30 90 0")):
            mover = f"testMission q3_mover_{tree}"
            target = f"testMission q3_breakable_{brush}"
            commands += [mover, target]
            if tree == 327:
                commands.append(path)
            if args.trees == "runner":
                commands.append(f"trigger q3_runner_{runner}")
            else:
                commands += ["setviewpos " + viewpoint, "waitMsec 550", "getviewpos",
                             "openq4_testInput 1900 attack", "waitMsec 2000", "openq4_testInput 0"]
                if tree == 327:
                    # Clear the landing lane after the swing so the player hull cannot pin Rosh on the bank.
                    commands += ["openq4_testInput 1100 left 127 back 127", "waitMsec 1300", "openq4_testInput 0", "getviewpos"]
            commands += ["waitMsec 2600", mover, target]
            if tree == 327:
                commands += [path, "waitMsec 5000", "testMission " + ACTOR, "testMission q3_usable_324"]
        commands += ["saveGame yavin_tree_check", "wait 30", "loadGame yavin_tree_check", "waitMsec 1800",
                     "testMission q3_mover_327", "testMission q3_mover_115", "testMission " + ACTOR]
    if args.direct_fire:
        commands = commands[:3] + [
            "waitMsec 4500", "notarget", "god",
            'spawn rosh_penin_noforce name performer origin "294 -4843 900" angle 90 '
            'weapon_none 0 weapon_attack bryar behavior bs_cinematic',
            "ai_debugActions performer", "waitMsec 500", "testMission performer",
            "script '$performer.jkxSetActor(\"SET_FIRE_WEAPON_NO_ANIM\", 1)'",
            "waitMsec 2700", "testMission performer",
            "script '$performer.jkxSetActor(\"SET_FIRE_WEAPON_NO_ANIM\", 0)'",
            "echo CEASE", "waitMsec 1500", "testMission performer",
        ]
    commands += ["echo ROSH_CHECK_END", "quit", ""]
    label = "yavin-companion" + ("-howlers" if args.howlers else "-" + args.trees if args.trees else "")
    if args.direct_fire:
        label += "-direct-fire"
    try:
        unit.write_text(UNIT, encoding="ascii")
        cfg.write_text("\n".join(commands), encoding="ascii")
        (profile / f"{label}-process.log").unlink(missing_ok=True)
        launch = ["+set", "in_mouse", "0", "+set", "in_joystick", "0", "+set", "r_mode", "-1",
                  "+set", "r_windowWidth", "1280", "+set", "r_windowHeight", "720",
                  "+set", "r_screen", os.environ.get("JKX_TEST_SCREEN", "1"),
                  "+set", "jkx_configured", str(int(bool(args.installed_profile))), "+set", "jkx_enhanceModel", "original",
                  "+exec", "configs/" + cfg.name]
        with staged_catalog() if args.installed_profile else nullcontext():
            log = native_run(RUNTIME / "jkx.exe", RUNTIME, args.q4.resolve(strict=True),
                             profile, cache, label, launch, 420 if args.installed_profile else 180,
                             cinematics=not args.direct_fire, visible=False, render_api="vulkan", script_quits=True)
        print(profile / f"jkx/logs/{label}.log")
        if args.direct_fire:
            active, _, stopped = log.partition("CEASE")
            shots = [int(t) for t in re.findall(r"^(\d+) performer: attack bryar ", active, re.M)]
            print(shots)
            if len(shots) != 3 or any(not 900 < b - a <= 1116 for a, b in zip(shots, shots[1:])):
                raise RuntimeError("Unexpected Bryar debounce")
            marker = "WEAPON_SHOT actor=performer weapon=weapon_bryar alt=0"
            if active.count(marker) != 3 or marker in stopped or "ROSH_CHECK_END" not in stopped:
                raise RuntimeError("Direct fire or cancellation failed")
            if re.findall(r"testMissionAnim: name=performer .*?torsoClip=(\S+)", log) != ["idle"] * 3:
                raise RuntimeError("Cinematic torso ownership changed")
            return
        if args.howlers:
            if not re.search(r"^JKX_SABER_TOGGLE active=0$", log, re.M):
                raise RuntimeError("The saber was still active before the Howler approach")
            if re.search(r"^JKX_DUELIST_HIT player1 q3_combat_actor_spawner_19[45]_actor ", log, re.M):
                raise RuntimeError("The tree swing hit a Howler during the approach")
            gates = re.findall(r"^HOWLER_GATE (\d+) (\d+) attack=(\d*)", log, re.M)
            print(gates)
            if [(count, inactive) for count, inactive, _ in gates] != [
                ("3", "1"), ("2", "1"), ("1", "1"), ("0", "0")
            ] or gates[1][2] not in ("1", "2", "3"):
                raise RuntimeError("Howler combat or the first puzzle gate failed")
            positions = re.findall(r"testMission: name=" + actor + r".*?origin=\(([^)]+)\)", log)
            if len(positions) != 3 or positions[0] == positions[1] or "ROSH_CHECK_END" not in log:
                raise RuntimeError("Missing autonomous Howler movement or incomplete session")
            check_howler_deaths(log)
            return
        for line in log.splitlines():
            if "ROSH_STATE" in line or "testMission: name=" + ACTOR in line:
                print(line)
        if "ROSH_CHECK_END" not in log:
            raise RuntimeError("Incomplete companion session")
        if (args.trees or not args.exercise) and "Game Map Init SaveGame" not in log:
            raise RuntimeError("Missing savegame restoration")
        if not (args.exercise or args.trees) and log.count("ROSH_STATE npc_roshFollow blaster_pistol 1 1") != 2:
            raise RuntimeError("Missing Rosh state before or after restore")
        if args.exercise or args.trees:
            positions = re.findall(r"testMission: name=" + ACTOR + r".*?origin=\(([^)]+)\)", log)
            # Speech samples both channels during the actual line. The later mission
            # inspection can already see idle after the help animation finishes.
            help_pose = re.search(
                rf"^(?:testMissionAnim: name={ACTOR} .*legsClip=BOTH_CIN_46 torsoClip=BOTH_CIN_46|"
                rf"JKX_FACE {ACTOR} \d+ [\d.]+ BOTH_CIN_46 BOTH_CIN_46 \|)", log, re.M)
            if not help_pose or len(positions) < 3:
                raise RuntimeError("Missing Academy help pose")
            if float(positions[2].split()[0]) <= float(positions[0].split()[0]) + 32:
                raise RuntimeError("Rosh did not start moving toward wp_rosh1")
        if args.trees:
            for tree, expected in ((327, (-77, 0, 0)), (115, (-77, -45, 0))):
                angles = re.findall(rf"testMissionAxis: name=q3_mover_{tree} angles=\(([^)]+)\)", log)
                print(tree, angles)
                # The native mover's final sampled axis can differ from the
                # requested rotation by hundredths of a degree. Reload must
                # still reproduce the exact sampled pose.
                poses = [tuple(map(float, sample.split())) for sample in angles]
                if (len(poses) != 3 or poses[0] != (0, 0, 0) or poses[1] != poses[2]
                        or not all(isclose(a, b, abs_tol=0.05) for a, b in zip(poses[1], expected, strict=True))):
                    raise RuntimeError("Tree rotation or persistence failed")
            if args.trees == "saber":
                for brush in (329, 326):
                    # BreakableBrush schedules removal 50 ms after hiding.
                    name = f"q3_breakable_{brush}"
                    before, hit, after = (log.find(marker) for marker in (
                        f"testMission: name={name} health=1 hidden=0 contents=1 ",
                        f"JKX_DUELIST_HIT player1 {name} ", f"testMission: missing={name}\n"))
                    if not 0 <= before < hit < after:
                        raise RuntimeError(f"Saber did not remove {brush}")
            if "JKX_NAVGOAL_UNREACHED" in log or "testMissionPath: blocked" not in log or len(positions) != 5:
                raise RuntimeError("Check tree route and script completion")
            if abs(float(positions[3].split()[0]) - 1296) > 64:
                raise RuntimeError("Rosh did not cross the activated bridge")
        if "ERROR:" in log or re.search(r"JKX_(BLASTER_UNAVAILABLE|VIEW_TARGET_INVALID|ACTOR_SET_UNSUPPORTED)", log):
            raise RuntimeError("Review companion script diagnostics")
    finally:
        cfg.unlink(missing_ok=True)
        unit.unlink(missing_ok=True)


if __name__ == "__main__":
    main()
