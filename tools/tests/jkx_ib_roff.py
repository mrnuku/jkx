# Copyright (C) 2026 JKX
"""IB11 installed Kejim Base cinematic3 hand attachment and ROFF continuity."""
import argparse
from pathlib import Path
import re
import time

from jkx_installed_gameplay import isolated_saves
from jkx_setup_recipes import CLIENT, ROOT, RUNTIME, native_run, staged_catalog


# The hand attachment on Kyle is distinct from the spinning mover on the desk.
# Inspect both without replacing either AFFECT or starting a track ourselves.
PROBE = """
void ibSpin() {
    entity desk = sys.getEntity("q3_mover_1713");
    entity doubleKyle = sys.getEntity("q3_cinematic3_kyle_1472");
    if (!desk || !doubleKyle) { return; }
    sys.println("IB_DESK scope=" + desk.getKey("roff_scope") + " clip=" + desk.getKey("roff_clip") +
                " frame=" + desk.getKey("roff_next_note") + " active=" + desk.getKey("roff_active") +
                " assignment=" + desk.getKey("roff_assignment") + " task=" + desk.getKey("script_roff_runner_1470_1715") +
                " held=" + doubleKyle.getKey("cinematicModelId"));
    if (!doubleKyle.getIntKey("cinematicModelId")) { return; }
    entity held = sys.getEntity("*" + (doubleKyle.getIntKey("cinematicModelId") & 4095));
    if (!held) { return; }
    sys.println("IB_HAND " + held.getKey("classname") + " " + held.getKey("model") + " " + held.getKey("joint"));
    if (held.getBindMaster() != doubleKyle || held.getKey("classname") != "cinematic_hand_prop" ||
        held.getKey("cinematic_prop_hand") != "1" || held.getKey("model") != "cinematic_crystal_prop_model" ||
        held.getKey("joint") == "") { return; }
    if (desk.getKey("roff_1_name") != "roff/cinematic3_crystal_rotate" ||
        desk.getKey("roff_clip") != "1" || !desk.getFloatKey("roff_active") ||
        desk.getKey("roff_assignment") != desk.getKey("roff_token") ||
        desk.getKey("script_roff_runner_1470_1715") != desk.getKey("roff_token")) { return; }
    vector pose = desk.getAngles();
    sys.println("IB_SPIN " + desk.getKey("roff_token") + " " + desk.getKey("roff_next_note") +
                " " + pose_z + " " + doubleKyle.getKey("cinematicModelId") + " " + held.getKey("joint"));
}
void ibLower() {
    entity desk = sys.getEntity("q3_mover_1713");
    if (!desk || desk.getKey("roff_0_name") != "roff/cinematic3_crystal_lower") { return; }
    float stopTime = sys.getTime() + 22;
    while (sys.getTime() < stopTime) {
        if (desk.getKey("roff_clip") == "0" && desk.getFloatKey("roff_complete") &&
            desk.getKey("roff_token") == desk.getKey("script_roff_runner_1470_3310")) {
            vector delta = desk.getOrigin() - desk.getVectorKey("roff_base_origin");
            sys.println("IB_LOWER " + desk.getKey("roff_token") + " " + delta);
            if (sys.vecLength(delta - desk.getVectorKey("roff_0_39_pos")) < 0.1 && delta_z < -15) {
                sys.println("IB_LANDED");
            }
            return;
        }
        sys.waitFrame();
    }
}
"""


def commands(slot, unit, restore):
    yield from ["developer 1", "d_icarus 2", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "com_showFPS 1", "com_showLightCount 1", "devmap jk2/kejim_base", "waitMsec 2000",
                "fs_debug 1", "touchFile maps/jk2/kejim_base.script", "fs_debug 0", "notarget", "god",
                "trigger q3_runner_1470", "waitMsec 700", f"testMission call ibSpin configs/{unit.name}", "wait 4"]
    if restore:
        # Session refuses ordinary manual saves in a cinematic. Its developer
        # autosave command uses the native checkpoint serialization path.
        yield from [f"testAutoSave {slot}", "waitMsec 650", "testMission call ibSpin", "wait 4",
                    f"loadGame {slot}", "wait 6", "echo IB_RESTORED", "testMission call ibSpin"]
    yield from ["waitMsec 500", "testMission call ibSpin", "wait 4", "testMission call ibLower",
                "waitMsec 23000", "echo IB_DONE", "quit"]


def check(log, bank, slot, restore):
    paths = re.findall(r"idFileSystem::OpenFileRead: maps/jk2/kejim_base\.script \(found in '([^']+)'\)", log)
    if not paths or any(Path(path).resolve() != bank for path in paths):
        raise RuntimeError(f"Unexpected Kejim Base script origins: {paths}")
    if "IB_DONE" not in log or re.search(r"^(?:FATAL|ERROR):", log, re.M):
        raise RuntimeError("Cinematic probe did not finish cleanly")
    samples = re.findall(r"^IB_SPIN (\d+) (\d+) ([-.\d]+) (\d+) (\S+)", log, re.M)
    if len(samples) != (4 if restore else 2) or len({(s[0], s[3], s[4]) for s in samples}) != 1:
        raise RuntimeError(f"Spinning crystal or right-hand attachment changed: {samples}")
    frames = [int(s[1]) for s in samples]
    if restore:
        before, marker, after = log.partition("IB_RESTORED")
        if (not marker or f"TEST_AUTOSAVE slot={slot} saved=1" not in before or
                "Game Map Init SaveGame" not in before or after.count("IB_SPIN ") != 2 or
                not frames[0] <= frames[2] < frames[1]):
            raise RuntimeError(f"Missing mid-spin restore or cursor rewind: {frames}")
    if not 0 < frames[-2] < frames[-1] <= 60 or float(samples[-2][2]) == float(samples[-1][2]):
        raise RuntimeError(f"Crystal did not rotate: {samples}")
    if "IB_LANDED" not in log:
        raise RuntimeError("Crystal did not switch tracks and finish at the authored lower endpoint")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--profile", type=Path, required=True)
    parser.add_argument("--restore", action="store_true", help="Reload during the first rotation")
    args = parser.parse_args()
    profile = args.profile.resolve(strict=True)
    cache = profile / "setup/content"
    bank = cache / "jkx/maps_jk2.pk4"
    if not profile.is_relative_to((ROOT / ".tmp").resolve()) or not bank.is_file() or not (profile / "setup/setup.cfg").is_file():
        parser.error("Use an existing isolated .tmp test profile with the Outcast campaign installed")
    label = f"ib11_crystal_{time.time_ns()}"
    unit = profile / "jkx/configs" / (label + ".script")
    unit.parent.mkdir(parents=True, exist_ok=True)
    cfg = unit.with_suffix(".cfg")
    launch = ["+set", "jkx_configured", "1", "+set", "jkx_enhanceModel", "original",
              "+set", "sys_allowMultipleInstances", "1", "+set", "win_allowMultipleInstances", "1",
              "+set", "r_vkHiddenWindowPresent", "0", "+set", "in_nograb", "1", "+set", "s_noSound", "0",
              "+set", "logFile", "1", "+set", "in_mouse", "0", "+set", "in_joystick", "0",
              "+set", "r_screen", "1", "+set", "r_mode", "-1", "+set", "r_windowWidth", "1280",
              "+set", "r_windowHeight", "720", "+exec", "configs/" + cfg.name]
    print(profile / "jkx/logs" / (label + ".log"), flush=True)
    created = []
    with staged_catalog(), isolated_saves(profile):
        try:
            for path, body in ((unit, PROBE), (cfg, "\n".join(commands(label, unit, args.restore)) + "\n")):
                with path.open("x", encoding="ascii") as output:
                    created.append(path)
                    output.write(body)
            log = native_run(CLIENT, RUNTIME, args.q4.resolve(strict=True), profile, cache, label, launch, 900,
                             visible=False, render_api="vulkan", script_quits=True, cinematics=True)
        finally:
            for path in created:
                path.unlink(missing_ok=True)
    print("\n".join(line for line in log.splitlines() if line.startswith("IB_")), flush=True)
    check(log, bank, label, args.restore)
    print("Kejim Base crystal passed")


if __name__ == "__main__":
    main()
