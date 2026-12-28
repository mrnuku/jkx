# Copyright (C) 2026 JKX
"""Save a campaign Grip before its first damage tick, then compare both branches."""
import argparse
from pathlib import Path
import re
import uuid

from jkx_campaign_disarm import ROOT, RUNTIME, native_run


def run(q4, title):
    profile = ROOT / ".tmp/jkx/test-profiles/campaign-world-mode-fixture"
    game = profile / "jkx"
    label = f"grip_{title}_{uuid.uuid4().hex[:8]}"
    cfg = game / f"configs/{label}.cfg"
    unit = cfg.with_suffix(".script")
    academy = title == "jk3"
    names = [label] + (["Checkpoint0", "Checkpoint1"] if academy else [])
    saves = [game / f"savegames/{name}.{ext}" for name in names for ext in ("save", "txt", "jpg")]
    for path in (cfg, unit, *saves):
        if not path.resolve().is_relative_to(game) or path.exists() or path.is_symlink():
            raise FileExistsError(path)
    commands = [
        "developer 1", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
        "com_showFPS 1", "com_showLightCount 1", "timescale 1",
        "devmap jk3/yavin1b" if academy else "devmap jk2/kejim_post",
        "waitMsec 16000" if academy else "waitMsec 7000", "god", "notarget",
    ]
    if academy:
        commands.append('spawn func_static name floor_probe angle 0 origin "294 -4843 900" '
                        'mins "-1200 -1200 -10" maxs "1200 1700 0" solid 1')
    eye, origin = ("300 -4643 971", "464 -4643 905") if academy else ("280 -1796 8", "444 -1796 -62")
    # testMission queues a script thread for the next game frame. Start it
    # after saving so a pending observation cannot replay on load. Let the
    # release sample finish before either loading or quitting.
    branch = ["testMission call watchGrip", "waitMsec 1500", "forceStop",
              "waitMsec 400", "testMission call inspectGrip", "wait 8"]
    commands += [
        f"setviewpos {eye} 0 0 0", "waitMsec 500",
        f'spawn stormtrooper name captive title {title} origin "{origin}" angle 180 '
        'behavior bs_wait ignoreEnemies 1 weapon_attack e11 team 1 neverDormant 1',
        f"testMission call setupGrip configs/{unit.name}", "waitMsec 650",
        "openq4_testInput 180 aimEye captive", "waitMsec 240", "force grip", "waitMsec 160",
        f"saveGame {label}", *branch, f"loadGame {label}", "waitMsec 100", *branch, "quit",
    ]
    script = """
void setupGrip() {
    $player1.setKey("force_grip_level", "2");
    $player1.setKey("forcePower", "100");
}
void inspectGrip() {
    entity target = sys.getEntity("captive");
    sys.println("GRIP_SAVE " + $player1.getIntKey("force_grip_target") + " " +
        target.getIntKey("force_grip_owner") + " " + $player1.getIntKey("force_grip_tick") + " " +
        $player1.getIntKey("forcePower") + " " + target.getHealth());
}
void watchGrip() {
    float tick = $player1.getIntKey("force_grip_tick");
    inspectGrip();
    while ($player1.getIntKey("force_grip_target") != 0) {
        sys.waitFrame();
        if ($player1.getIntKey("force_grip_tick") != tick) {
            tick = $player1.getIntKey("force_grip_tick");
            inspectGrip();
        }
    }
}
"""
    cfg.parent.mkdir(parents=True, exist_ok=True)
    try:
        with cfg.open("x", encoding="ascii") as output:
            output.write("\n".join(commands) + "\n")
        with unit.open("x", encoding="ascii") as output:
            output.write(script)
        native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(), profile, ROOT / ".tmp/jkx/runtime-cache",
                   label, ["+exec", "configs/" + cfg.name], 300, visible=True, render_api="vulkan")
    finally:
        for path in (cfg, unit, *saves):
            path.unlink(missing_ok=True)
    text = (game / f"logs/{label}.log").read_text(errors="replace")
    before, marker, after = text.partition("Game Map Init SaveGame")
    pattern = r"GRIP_SAVE (-?\d+) (-?\d+) (\d+) (\d+) (\d+)"
    branches = [[tuple(map(int, row)) for row in re.findall(pattern, part)] for part in (before, after)]
    print(label, branches)
    assert marker and all(len(rows) >= 3 for rows in branches)
    assert branches[0][0] == branches[1][0]
    for start, *pulses, release in branches:
        assert start[0] and start[1] and start[2] and start[3] == 80
        # Rank two first fires at 1000 ms, then at random 250–1000 ms
        # intervals. Compare the first pulse and check every extra pulse
        # against its own branch rather than expecting identical RNG timing.
        previous = start
        for damage in pulses:
            assert damage[:2] == start[:2] and damage[2] > previous[2]
            assert damage[3:] == (previous[3] - 3, previous[4] - 6)
            previous = damage
        assert release[:2] == (0, 0) and release[2] == previous[2] and release[4] == previous[4]
    assert branches[0][1][3:] == branches[1][1][3:]


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--title", choices=("jk2", "jk3"))
    args = parser.parse_args()
    for title in ([args.title] if args.title else ["jk2", "jk3"]):
        run(args.q4, title)
