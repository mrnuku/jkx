# Copyright (C) 2026 JKX
"""Exercise converted Kejim mission callbacks in an existing isolated SP profile."""
import argparse
from contextlib import nullcontext
from pathlib import Path
import re
import time

from jkx_installed_gameplay import isolated_saves
from jkx_setup_recipes import CLIENT, ROOT, RUNTIME, native_run, staged_catalog

# Set up only the console pose. Exercise the original actors' callbacks without
# replaying the opening shuttle encounter or requiring use-button alignment.
PROBES = """
void kcPose() {
    entity actor = sys.getEntity("q3_jan_347");
    sys.println("KC_DOOR " + actor.getKey("behavior") + " " + actor.getFloatKey("hold_disable_enemy_proximity"));
    actor.playBodyAnim("BOTH_CONSOLE1");
    actor.jkxHoldAnim();
}
void kcJan() {
    entity actor = sys.getEntity("q3_jan_347");
    sys.println("KC_JAN " + actor.jkxTestFloatVar("SET_IGNOREENEMIES", 17, 524288) + " " +
                actor.getFloatKey("anim_hold_until") + " " + actor.jkxTestFloatVar("SET_CROUCHED", 17, 1));
}
void kcRescue() {
    icarus_runner_51(sys.getEntity("q3_trigger_51"));
}
void kcCombat() {
    icarus_runner_106_affect_41(sys.getEntity("q3_jan_347"));
}
void kcRadar() {
    icarus_runner_256(sys.getEntity("q3_trigger_256"));
}
void kcAngle() {
    entity dish = sys.getEntity("q3_mover_352");
    sys.println("KC_ANGLE " + dish.jkxGetFloatVar("dish_angle"));
}
"""


def commands(case, unit, installed=False, save=None):
    level = "kejim_base" if case == "base" else "kejim_post"
    yield from ["developer 1", "d_icarus 2", "com_skipLoadingContinue 1", "com_showFPS 1", "com_showLightCount 1",
                "devmap jk2/" + level, "waitMsec 16000", "notarget", "god"]
    if installed:
        yield from ["fs_debug 1", f"touchFile maps/jk2/{level}.script", "fs_debug 0"]
    if case == "jan":
        yield from ["trigger q3_runner_338", "waitMsec 300", "testMission call kcPose " + unit,
                    "wait 6", "testMission call kcJan", "testMission q3_jan_347",
                    "wait 5", "trigger q3_runner_301", "waitMsec 9000", "testMission call kcJan",
                    "testMission q3_jan_347", "wait 5", "testMission call kcRescue", "waitMsec 500",
                    "testMission call kcJan", "wait 5", "testMission call kcCombat", "waitMsec 500",
                    "testMission call kcJan", "testMission q3_jan_347"]
    elif case == "radar":
        yield from ["g_autoSkipCinematics 0", "testMission q3_ref_tag_radar_cam",
                    "testMission call kcAngle " + unit, "wait 5", "testMission call kcRadar",
                    "waitMsec 750", "viewpos", "waitMsec 1700", "viewpos", "testMission call kcAngle",
                    "waitMsec 10000", "viewpos", "testMission q3_mover_352"]
    else:
        start = ["trigger q3_runner_1563", "waitMsec 4500" if save else "waitMsec 3500", "listThreads"]
        if save:
            # The first use is complete. Resume inside the second three-second
            # wait and require the off edge before another on edge.
            start += [f"saveGame {save}", "wait 15", f"loadGame {save}", "wait 10",
                      "echo KC_RESTORED", "listThreads"]
        # A restarted wait would still be sleeping at 2.2 seconds. A resumed
        # one has about 1.5 seconds left before the first transition.
        stop = ["trigger q3_runner_557", "waitMsec 2200", "echo KC_CHECK"] if save else [
            "trigger q3_runner_557", "waitMsec 3000"]
        for action in ([], start, stop, ["waitMsec 3200", "listThreads"]):
            yield from action
            yield from ["testMission q3_trigger_133", "testMission q3_fx_545"]
    yield from ["wait 10", "echo KC_FINISHED", "quit"]


def check(case, log, restore=False):
    if not re.search(r"(?m)^KC_FINISHED", log):
        raise RuntimeError("Callback sequence did not finish")
    if case == "jan":
        if not re.search(r"KC_DOOR bs_default 1(?:\.0+)?\s", log):
            raise RuntimeError("Jan did not release escort movement for the door order")
        rows = [tuple(map(float, row)) for row in re.findall(r"KC_JAN ([\d.-]+) ([\d.-]+) ([\d.-]+)", log)]
        if (len(rows) < 4 or [row[0] for row in rows[:4]] != [1, 1, 1, 0]
                or not rows[0][1] or rows[1][1] or rows[1][2] != 1 or rows[2][2]):
            raise RuntimeError(f"Jan ignore, hold and crouch sequence failed: {rows[:4]}")
    elif case == "radar":
        angles = [float(x) for x in re.findall(r"KC_ANGLE ([\d.-]+)", log)]
        views = re.findall(r"origin: \(([-.\d ]+)\) angles:", log)
        camera = (-336, 2632, -216)
        positions = [tuple(map(float, pos.split())) for pos in views[:3]]
        if angles[:2] != [0, 1] or len(positions) != 3 or positions[:2] != [camera, camera] or positions[2] == camera:
            raise RuntimeError(f"Radar angle or camera return failed: {angles[:2]}, {positions}")
    else:
        if restore:
            before, marker, after = log.partition("KC_RESTORED")
            waiting = "jkx:q3_runner_1563:icarus_runner_1563"
            if not marker or "Game Map Init SaveGame" not in before or waiting not in before:
                raise RuntimeError("Missing Kejim Base live coolant thread or restored save")
            early, checkpoint, late = after.partition("KC_CHECK")
            pattern = r"JKX_SOURCE_USE_EMPTY runner_1563:(\d+): 'coolant'"
            edges = re.findall(pattern, early), re.findall(pattern, late)
            if not checkpoint or edges != (["118"], ["50"]) or early.count(waiting) != 1:
                raise RuntimeError(f"Expected one resumed coolant thread and timed off/on edges, got {edges}")
        for offset in (118, 50):
            if f"JKX_SOURCE_USE_EMPTY runner_1563:{offset}: 'coolant'" not in log:
                raise RuntimeError(f"Missing live target lookup at cycle offset {offset}")
        for actor in ("q3_trigger_133", "q3_fx_545"):
            states = re.findall(r"testMission: (name|missing)=" + actor + r"\b", log)
            if states[:4] != ["name", "name", "missing", "missing"]:
                raise RuntimeError(f"Coolant activation/shutdown failed for {actor}: {states[:4]}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--profile", type=Path, required=True)
    parser.add_argument("--installed", action="store_true", help="Require the profile's managed Outcast map bank")
    parser.add_argument("--case", choices=["post", "jan", "radar", "base"], default="post")
    parser.add_argument("--restore", action="store_true", help="Reload the active Base coolant cycle")
    args = parser.parse_args()
    if args.restore and args.case != "base":
        parser.error("--restore requires --case base")
    profile = args.profile.resolve(strict=True)
    if not profile.is_dir() or not profile.is_relative_to((ROOT / ".tmp").resolve()):
        parser.error("--profile requires an existing isolated test directory under .tmp")
    cache = profile / "setup/content" if args.installed else ROOT / ".tmp/jkx/runtime-cache"
    if args.installed and not (cache / "jkx/maps_jk2.pk4").is_file():
        parser.error("--installed requires setup/content/jkx/maps_jk2.pk4 in the selected profile")
    with (staged_catalog() if args.installed else nullcontext()), isolated_saves(profile):
        run(args, profile, cache)


def run(args, profile, cache):
    configs = profile / "jkx/configs"
    configs.mkdir(parents=True, exist_ok=True)
    for case in (["jan", "radar"] if args.case == "post" else [args.case]):
        label = f"kejim-{case}-{time.time_ns()}"
        unit = configs / (label + ".script")
        cfg = unit.with_suffix(".cfg")
        print(f"{case} log: {profile / 'jkx/logs' / (label + '.log')}", flush=True)
        try:
            if case != "base":
                unit.write_text(PROBES, encoding="ascii")
            save = label.replace("-", "_") if args.restore else None
            cfg.write_text("\n".join(commands(case, f'"configs/{unit.name}"', args.installed, save)) + "\n", encoding="ascii")
            launch = ["+set", "r_vkHiddenWindowPresent", "0", "+set", "in_nograb", "1",
                      "+set", "s_noSound", "1", "+set", "logFile", "1",
                      "+set", "in_joystick", "0", "+set", "r_screen", "1",
                      "+set", "in_mouse", "0", "+set", "r_mode", "-1", "+set", "r_windowWidth", "1280",
                      "+set", "r_windowHeight", "720", "+exec", "configs/" + cfg.name]
            if args.installed:
                launch[:0] = ["+set", "jkx_configured", "1", "+set", "jkx_enhanceModel", "original",
                              "+set", "win_allowMultipleInstances", "1", "+set", "sys_allowMultipleInstances", "1"]
            log = native_run(CLIENT, RUNTIME, args.q4.resolve(strict=True), profile, cache, label, launch, 900,
                             visible=False, render_api="vulkan", script_quits=True)
            if args.installed:
                level = "kejim_base" if case == "base" else "kejim_post"
                paths = re.findall(rf"idFileSystem::OpenFileRead: maps/jk2/{level}\.script \(found in '([^']+)'\)", log)
                if not paths or any(Path(path).resolve() != cache / "jkx/maps_jk2.pk4" for path in paths):
                    raise RuntimeError(f"Unexpected {level} script origin: {paths}")
            check(case, log, args.restore)
            print(f"{case} passed")
        finally:
            unit.unlink(missing_ok=True)
            cfg.unlink(missing_ok=True)


if __name__ == "__main__":
    main()
