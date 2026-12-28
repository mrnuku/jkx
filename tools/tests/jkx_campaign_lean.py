# Copyright (C) 2026 JKX
"""Probe SP Use/strafe, a physical switch and Academy dodge holds in the staged game."""
import argparse
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


SCRIPT = """scriptEvent float jkxSetActor( string field, float value );
scriptEvent float jkxSetBrushVisible( float visible );
scriptEvent float jkxTryTeleport( vector dest );
void leanOrigin() {
    $player1.setOrigin('ORIGIN');
    $player1.setViewAngles('0 90 0');
    $player1.setLinearVelocity('0 0 0');
}
void leanLock() {
    $player1.setKey("script_player_locked", "1");
}
void leanUnlock() {
    $player1.setKey("script_player_locked", "0");
}
void watchSpawnGuard() {
    $player1.setKey("spawn_attack_lock", "1");
    sys.wait(0.1);
    sys.println("SPAWN_GUARD " + $player1.getFloatKey("spawn_attack_lock"));
}
void leanSample() {
    sys.println("LEAN_STATE " + $player1.getFloatKey("leanofs") + " " +
                $player1.getFloatKey("leanStopDebounceTime") + " " +
                $player1.getFloatKey("leanDodgeUntil") + " " + $player1.getFloatKey("useTime"));
}
void gateSwitch() {
    entity button = sys.getEntity("lean_button");
    entity blocker = sys.getEntity("lean_blocker");
    vector source = button.getOrigin();
    vector dest = blocker.getOrigin();
    if (!blocker.jkxSetBrushVisible(0) || !blocker.isHidden()) { return; }
    if (button.jkxTryTeleport(dest) != 0 || button.getOrigin() != source) { return; }
    if (!blocker.jkxSetBrushVisible(1) || blocker.isHidden()) { return; }
    blocker.setOrigin(dest + '0 100 0');
    if (button.jkxTryTeleport(dest) != 1 || button.getOrigin() != dest) { return; }
    if (button.jkxTryTeleport(source) != 1 || button.getOrigin() != source) { return; }
    if (!button.jkxSetActor("SET_PLAYER_USABLE", 0)) { return; }
    sys.println("LEAN_GATE_DISABLED");
}
void unlockSwitch() {
    entity button = sys.getEntity("lean_button");
    if (button.getFloatKey("use_ready_at") || !button.jkxSetActor("SET_PLAYER_USABLE", 1)) { return; }
    sys.println("LEAN_GATE_ENABLED");
}
void watchSwitch() {
    entity button = sys.getEntity("lean_button");
    float last = 0;
    float deadline = sys.getTime() + 1.65;
    while (sys.getTime() < deadline) {
        float stamp = button.getFloatKey("use_ready_at");
        if (stamp > last) {
            sys.println("LEAN_SWITCH " + stamp);
            last = stamp;
        }
        sys.waitFrame();
    }
}
"""


def run(q4, title):
    academy = title == "jk3"
    label = "lean_" + title
    x, y, z = (294, -4843, 900) if academy else (800, -1220, -30)
    config = PROFILE / "jkx/configs"
    setup = config / (label + ".script")
    cfg = config / (label + ".cfg")
    commands = ["com_showFPS 1", "com_showLightCount 1", "developer 1", "com_skipLoadingContinue 1"]
    if academy:
        commands += ["devmap jk3/yavin1b", "waitMsec 9500",
                     f'spawn func_static name pad angle 0 origin "{x} {y} {z}" mins "-400 -400 -10" maxs "400 450 0" solid 1']
    else:
        commands += ["devmap jk2/pit", "waitMsec 1500", "remove tavion"]
    commands += ["god", "notarget", "pm_thirdPerson 0", "waitMsec 1000",
                 f"testMission call leanOrigin configs/{setup.name}", "waitMsec 1000"]
    cases = []

    def sample(name):
        cases.append(name)
        commands.extend([f"echo BEGIN_{name}", "testMission call leanSample", "wait 3",
                         "getviewpos", "testMission player1", f"echo END_{name}"])

    sample("rest")
    # Replay the first living command with primary held. A lean consumes
    # primary before Pmove checks the lock, so the second probe must release.
    commands += ["openq4_testInput 1200 attack", "testMission call watchSpawnGuard", "waitMsec 300",
                 "openq4_testInput 0", "waitMsec 300"]
    commands += ["openq4_testInput 1400 use right 127", "waitMsec 450"]
    sample("right")
    commands += ["openq4_testInput 1200 attack use right 127", "testMission call watchSpawnGuard",
                 "waitMsec 300"]
    commands += ["openq4_testInput 1200 use", "waitMsec 440"]
    sample("stationary")
    commands += ["openq4_testInput 1200 use left 127", "waitMsec 510"]
    sample("left")
    commands += ["openq4_testInput 0", "waitMsec 870"]
    sample("released")
    commands += [f'spawn func_static solid 1 name lean_wall angle 0 origin "{x + 28} {y} {z + 55}" '
                 'mins "-3 -80 -54" maxs "3 80 54"', "waitMsec 230",
                 "openq4_testInput 1600 use right 127", "waitMsec 450"]
    sample("blocked")
    commands += ["remove lean_wall", "waitMsec 310"]
    sample("unblocked")
    commands += ["openq4_testInput 0", "waitMsec 850", "pm_thirdPerson 1",
                 "testMission call leanOrigin", "waitMsec 700"]
    if academy:
        commands += ["openq4_testInput 2000 use right 127", "waitMsec 360"]
        sample("dodge")
        commands += ["testMission call leanLock", "waitMsec 240"]
        sample("interrupted")
        commands += ["openq4_testInput 0", "testMission call leanUnlock", "waitMsec 500",
                     "openq4_testInput 1250 use left 127", "waitMsec 360"]
        sample("restart")
        commands += ["openq4_testInput 0", "waitMsec 900"]
        sample("recovered")
    # A one-millisecond target cooldown makes the command cadence observable.
    commands += [f'spawn func_static solid 1 name lean_button angle 0 origin "{x} {y + 48} {z + 50}" '
                 'mins "-14 -3 -48" maxs "14 3 48" usable 1 aim_use 1 player_use_brush 1 use_cooldown_ms 1',
                 f'spawn func_static solid 1 name lean_blocker angle 0 origin "{x - 64} {y + 48} {z + 50}" '
                 'mins "-14 -3 -48" maxs "14 3 48"',
                 "waitMsec 550", "testMission lean_button", "testMission call gateSwitch", "waitMsec 100",
                 "openq4_testInput 600 use", "waitMsec 1100", "testMission call unlockSwitch",
                 "waitMsec 300", "testMission call watchSwitch",
                 "openq4_testInput 1150 use", "waitMsec 1800", "quit"]
    config.mkdir(parents=True, exist_ok=True)
    with setup.open("x", encoding="ascii") as output:
        output.write(SCRIPT.replace("ORIGIN", f"{x} {y} {z + 2}"))
    try:
        with cfg.open("x", encoding="ascii") as output:
            output.write("\n".join(commands) + "\n")
        try:
            (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
            log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True), PROFILE,
                             ROOT / ".tmp/jkx/runtime-cache", label, ["+exec", "configs/" + cfg.name],
                             240, visible=True, render_api="vulkan")
        finally:
            cfg.unlink()
    finally:
        setup.unlink()

    guards = [int(float(value)) for value in re.findall(r"SPAWN_GUARD ([.\d]+)", log)]
    if guards != [1, 0]:
        raise AssertionError((title, "filtered primary", guards))
    states = {}
    poses = {}
    eyes = {}
    for case in cases:
        match = re.search(rf"^BEGIN_{case}\s+(.*?)^END_{case}\s", log, re.M | re.S)
        if not match:
            raise AssertionError(f"Missing {title} {case} segment")
        state = re.search(r"LEAN_STATE ([-.\d]+) ([-.\d]+) ([-.\d]+) ([-.\d]+)", match[1])
        pose = re.search(r"testMissionAnim: name=player1 .*?legsClip=(\w+) torsoClip=(\w+)", match[1])
        eye = re.search(r"^\(([-.\d]+)\s+[-.\d]+\s+[-.\d]+\)\s+[-.\d]+", match[1], re.M)
        if not (state and pose and eye):
            raise AssertionError((title, case, match[1]))
        states[case] = tuple(int(float(item)) for item in state.groups())
        poses[case] = pose.groups()
        eyes[case] = float(eye[1])
        print(title, case, states[case], poses[case], eyes[case])
    for case, offset in (("rest", 0), ("right", 32), ("left", -32), ("stationary", 32 if academy else 0),
                         ("released", 0), ("unblocked", 32)):
        # PM_UpdateViewAngles stops masking Use after 20 commands. Held Use
        # can repeat while stationary even when Academy retains the lean.
        _, debounce, _, use_time = states[case]
        if case == "stationary":
            if debounce or not 0 < use_time <= 250:
                raise AssertionError((title, "stationary use", states[case]))
        elif use_time:
            raise AssertionError((title, "unexpected use", case, states[case]))
        if states[case][0] != offset:
            raise AssertionError((title, case, states[case]))
    if (states["right"][1] != 19 or not 0 < states["blocked"][0] < 24 or
            not eyes["left"] + 22 < eyes["rest"] < eyes["right"] - 22 or
            abs(eyes["released"] - eyes["rest"]) > 2):
        raise AssertionError((title, states, eyes))
    if academy:
        for case, direction in (("dodge", "R"), ("restart", "L")):
            if poses[case] != (f"BOTH_DODGE_HOLD_{direction}",) * 2 or not states[case][2] or states[case][3]:
                raise AssertionError((case, poses[case], states[case]))
        for case in ("interrupted", "recovered"):
            if any(states[case]) or any("DODGE" in clip for clip in poses[case]):
                raise AssertionError((case, poses[case], states[case]))
    if "LEAN_GATE_DISABLED" not in log or "LEAN_GATE_ENABLED" not in log:
        raise AssertionError((title, "scripted visibility, occupancy or player-use gate"))
    events = [int(float(stamp)) for stamp in re.findall(r"LEAN_SWITCH ([.\d]+)", log)]
    print(title, "switch", events)
    if len(events) != 5 or any(not 250 <= right - left <= 285 for left, right in zip(events, events[1:])):
        raise AssertionError((title, "use repeat", events))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--title", choices=("jk2", "jk3"))
    args = parser.parse_args()
    for title in ([args.title] if args.title else ("jk2", "jk3")):
        run(args.q4, title)
