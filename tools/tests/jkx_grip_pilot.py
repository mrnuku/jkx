# Copyright (C) 2026 JKX
"""Trace Academy Grip into empty, enclosed and exposed seats, then restore the ejected pilot."""
import argparse
from pathlib import Path
import re
import uuid

from jkx_campaign_disarm import ROOT, RUNTIME, native_run


SCRIPT = """
void boardPilots() {
    // These are console spawns, not map entities bound at script startup.
    entity concealed = sys.getEntity("concealed");
    entity scout = sys.getEntity("scout");
    concealed.enterVehicle(sys.getEntity("closedride"));
    scout.enterVehicle(sys.getEntity("ride"));
    $player1.setKey("force_grip_level", "2");
    $player1.setKey("forcePower", "100");
    // Keep auto-acquisition from bypassing the actual vehicle trace.
    $player1.setKey("lookEnemy", "0");
    $player1.setKey("lookTargetClearTime", "999999");
}
void aimPilot(entity seat) {
    float joint = $player1.getJointHandle("lhand");
    vector point;
    vector angles;
    vector view;
    float frames = 8;
    while (frames > 0) {
        point = seat.getOrigin() + '0 0 12';
        angles = sys.VecToAngles(point - $player1.getJointPos(joint));
        // Event_SetViewAngles takes roll, yaw, pitch.
        view_x = 0;
        view_y = angles_y;
        view_z = angles_x;
        $player1.setViewAngles(view);
        frames -= 1;
        sys.waitFrame();
    }
}
void aimEmpty() { aimPilot(sys.getEntity("emptyride")); }
void aimClosed() { aimPilot(sys.getEntity("closedride")); }
void aimExposed() { aimPilot(sys.getEntity("ride")); }
void inspectPilot() {
    entity scout = sys.getEntity("scout");
    entity concealed = sys.getEntity("concealed");
    sys.println("PILOT_STATE " + $player1.getIntKey("force_grip_target") + " " +
        scout.getIntKey("force_grip_owner") + " " + concealed.getIntKey("force_grip_owner") + " " +
        $player1.getIntKey("forcePower") + " " + scout.getHealth() + " " +
        $player1.getIntKey("force_grip_tick") + " t=" + (sys.getTime() * 1000));
}
void watchPilot() {
    float tick = $player1.getIntKey("force_grip_tick");
    // Both branches inherit the same first deadline. Leave time for the
    // maximum second interval (1000 ms) and strict greater-than tick checks.
    float stopAt = tick + 1050;
    inspectPilot();
    while ($player1.getIntKey("force_grip_target") != 0 && sys.getTime() * 1000 + 0.5 < stopAt) {
        sys.waitFrame();
        if ($player1.getIntKey("force_grip_tick") != tick) {
            tick = $player1.getIntKey("force_grip_tick");
            inspectPilot();
        }
    }
    // Event_SetActor immediately releases the live channel on rank removal.
    // Sample before the next frame can regenerate any of the spent energy.
    $player1.jkxSetActor("SET_FORCE_GRIP_LEVEL", 0);
    inspectPilot();
}
"""


def check(log, restore):
    before, marker, after = log.partition("Game Map Init SaveGame")
    assert bool(marker) == restore
    for seat, driver in (("closedride", "concealed"), ("ride", "scout")):
        assert re.search(rf"mount \d+ {seat} driver {driver}\b", before), seat
    traces = re.findall(r"gripPilot (\w+) driver (\w+) visible=(\d)", log)
    assert traces == [("emptyride", "none", "0"), ("closedride", "concealed", "0"),
                      ("ride", "scout", "1")], traces
    assert re.findall(r"gripEject (\w+) driver (\w+)", log) == [("ride", "scout")]

    def samples(text):
        pattern = r"PILOT_STATE (-?\d+) (-?\d+) (-?\d+) (\d+) (\d+) (\d+) t=(\d+(?:\.\d+)?)"
        return [(*map(int, row[:-1]), round(float(row[-1]))) for row in re.findall(pattern, text)]

    rows = samples(before)
    assert len(rows) >= 6 and rows[0][:-1] == rows[1][:-1] and rows[0][:4] == (0, 0, 0, 100), rows
    branches = [rows[2:]]
    if restore:
        branches.append(samples(after))
    for branch in branches:
        assert len(branch) >= 4, branch
        start, *pulses, release = branch
        # The watcher starts at a different point in the pre-damage window
        # after loading. Only the already scheduled deadline is serialized.
        assert start[:-1] == branches[0][0][:-1] and start[0] and start[1] and start[6] < start[5], branch
        assert start[2:5] == (0, 80, rows[0][4]), branch
        previous = start
        for pulse in pulses:
            assert pulse[:3] == start[:3] and pulse[5] > previous[5], branch
            assert pulse[3:5] == (previous[3] - 3, previous[4] - 6), branch
            assert 0 < pulse[6] - previous[5] <= 20 and 250 <= pulse[5] - pulse[6] <= 1000, branch
            previous = pulse
        assert release[:3] == (0, 0, 0) and release[3:6] == previous[3:6], branch
        assert 1050 <= release[6] - start[5] < 1070, branch
        # GripTickDelay draws from the shared simulation RNG after each hit.
        # Check each new deadline above, including the final unconsumed one.
        # Neither the first damage frame nor the scripted release can drift.
        assert pulses[0][:5] == branches[0][1][:5] and pulses[0][6] == branches[0][1][6], branches
        assert release[6] == branches[0][-1][6] and release[6] <= previous[5] + 16, branches
    print(traces, branches)


def run(q4, restore):
    profile = ROOT / ".tmp/jkx/test-profiles/campaign-world-mode-fixture"
    game = profile / "jkx"
    label = "grip_pilot_" + uuid.uuid4().hex[:8]
    cfg = game / f"configs/{label}.cfg"
    unit = cfg.with_suffix(".script")
    saves = [game / f"savegames/{name}.{ext}" for name in (label, "Checkpoint0", "Checkpoint1")
             for ext in ("save", "txt", "jpg")]
    for path in (cfg, unit, *saves):
        if not path.resolve().is_relative_to(game) or path.exists() or path.is_symlink():
            raise FileExistsError(path)
    commands = [
        "developer 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
        "com_showFPS 1", "com_showLightCount 1", "timescale 1",
        "devmap jk3/yavin1b", "waitMsec 16000", "god", "notarget",
        'spawn func_static name floor_probe angle 0 origin "294 -4843 900" '
        'mins "-1200 -1200 -10" maxs "1200 1700 0" solid 1',
        "setviewpos 300 -5443 971 0 0 0", "waitMsec 500",
    ]
    lanes = [("Empty", -5443, "emptyride", None), ("Closed", -5043, "closedride", "concealed"),
             ("Exposed", -4643, "ride", "scout")]
    for case, y, seat, driver in lanes:
        hidden = " def_position mount_walker_position" if case == "Closed" else ""
        commands.append(f'spawn jk3_vehicle_swoop name {seat} angle 0 origin "520 {y} 905" '
                        f'trace_vehicle 1 neverDormant 1{hidden}')
        if driver:
            commands.append(f'spawn academy_saboteursniper name {driver} team 1 origin "520 {y+90} 905" '
                            'angle 0 behavior bs_wait ignoreEnemies 1 neverDormant 1')
    commands += ["waitMsec 650", f"testMission call boardPilots configs/{unit.name}", "waitMsec 2000"]
    for case, y, _, driver in lanes:
        commands += [f"setviewpos 300 {y} 971 0 0 0", "waitMsec 500", f"testMission call aim{case}",
                     "waitMsec 300", "force grip", "waitMsec 160"]
        if driver != "scout":
            commands += ["testMission call inspectPilot", "wait 6", "forceStop", "waitMsec 1200"]
    # This wait only keeps loadGame/quit behind the observer. The script alone
    # performs and records release on the saved simulation timeline.
    branch = ["testMission call watchPilot", "waitMsec 3400"]
    if restore:
        commands += [f"saveGame {label}", *branch, f"loadGame {label}", "waitMsec 100"]
    commands += [*branch, "quit"]
    cfg.parent.mkdir(parents=True, exist_ok=True)
    print(label, flush=True)
    try:
        with cfg.open("x", encoding="ascii") as output:
            output.write("\n".join(commands) + "\n")
        with unit.open("x", encoding="ascii") as output:
            output.write(SCRIPT)
        native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(), profile, ROOT / ".tmp/jkx/runtime-cache",
                   label, ["+exec", "configs/" + cfg.name], 300, visible=True, render_api="vulkan")
    finally:
        for path in (cfg, unit, *saves):
            path.unlink(missing_ok=True)
    check((game / f"logs/{label}.log").read_text(errors="replace"), restore)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--no-restore", action="store_true", help="Probe seat selection and ejection without loading")
    args = parser.parse_args()
    run(args.q4, not args.no_restore)
