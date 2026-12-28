# Copyright (C) 2026 JKX
"""Exercise Academy actor override, Sight and restoration in the two-area saber_return_portal fixture."""
from jkx_academy_force import PROFILE, ROOT, RUNTIME, Path, argparse, native_run, re

UNIT = """
void setupSight() {
    $player1.setKey("title", "jk3");
    $player1.setKey("force_sight_level", "3");
    $player1.setKey("force_protect_level", "3");
    $player1.setKey("forcePower","100");
}
void firstRank() {
    $player1.setKey("force_sight_level","1");
}
void setupDrain() {
    $player1.setKey("force_drain_level", "3");
    $player1.setKey("forcePower","100");
    $player1.setHealth(40);
}
void inspectSight() {
    sys.println("SIGHT_STATE " + $player1.getKey("force_sight_until") + " " +
                $player1.getKey("force_protect_until") + " " + $player1.getKey("forcePower"));
}
"""


def check_projection():
    from PIL import Image

    # Ignore the aiming reticle. Count the body in the lower half of the aperture.
    counts = {}
    hints = {}
    pickups = {}
    for case in ("closed", "first", "active", "restored", "off"):
        path = PROFILE / "jkx/screenshots" / f"sight-{case}.png"
        with Image.open(path) as frame:
            w, h = frame.size
            body = frame.convert("RGB").crop((w * 46 // 100, h * 54 // 100, w * 54 // 100, h * 65 // 100))
            counts[case] = sum(r > 18 and r > 2 * max(b, g) for r, g, b in (body.get_flattened_data() if hasattr(body, "get_flattened_data") else body.getdata()))
            # Sample the station's outer half above the swaying blue blade.
            # The floating E-11 projects just above 60% height at 16:9.
            hint = frame.convert("RGB").crop((w * 59 // 100, h * 48 // 100, w * 62 // 100, h * 58 // 100))
            pickup = frame.convert("RGB").crop((w * 37 // 100, h * 55 // 100, w * 43 // 100, h * 68 // 100))
            hints[case] = sum(b > 30 and b > 2 * max(r, g) for r, g, b in
                              (hint.get_flattened_data() if hasattr(hint, "get_flattened_data") else hint.getdata()))
            pickups[case] = sum(min(r, g) > 30 and min(r, g) > 2 * b for r, g, b in
                                (pickup.get_flattened_data() if hasattr(pickup, "get_flattened_data") else pickup.getdata()))
    print("Sight pixels", counts, "hints", hints, "pickups", pickups)
    assert max(hints["closed"], hints["off"], pickups["closed"], pickups["off"], pickups["first"]) < 20
    assert min(hints["first"], hints["active"], hints["restored"]) > 500
    assert min(pickups["active"], pickups["restored"]) > 80
    assert max(counts["closed"], counts["off"]) < 20
    assert min(counts["active"], counts["restored"]) > 300


def run(q4):
    name = "academy-sight"
    unit = PROFILE / "jkx/configs/academy_sight.script"
    cfg = unit.with_suffix(".cfg")
    commands = ["developer 1", "g_debugWeapon 1", "com_showFPS 1", "com_showLightCount 1",
                "com_skipLoadingContinue 1", "devmap jk2/saber_return_portal", "wait 90",
                "notarget", "testMission call setupSight configs/" + unit.name, "wait 5",
                'spawn rosh_penin_noforce name witness title jk3 team 1 ignore_enemies 1 origin "146 0 4" angle 180 passive 1 neverDormant 1',
                'spawn item_e11 name pickup origin "120 65 16" angle 90',
                'spawn func_static name hint model models/jk2/items/a_shield_converter.lwo forcevisible 1 origin "120 -65 4"',
                "setviewpos -160 0 72 5 0 0", "wait 60", "testMission witness",
                'screenshot "screenshots/sight-open.png"', "trigger gate", "wait 35",
                'screenshot "screenshots/sight-closed.png"', "testMission call firstRank", "waitMsec 120",
                "force_sight", "wait 35", 'screenshot "screenshots/sight-first.png"', "waitMsec 1900",
                "force_sight", "wait 10", "testMission call setupSight", "waitMsec 120", "force_protect", "waitMsec 64", "force_sight", "wait 35",
                "testMission call inspectSight", "wait 24", 'screenshot "screenshots/sight-active.png"',
                "saveGame academy_sight", "wait 30", "waitMsec 1800", "force_sight", "wait 15",
                "echo BEFORE_RELOAD", "loadGame academy_sight", "wait 65", "echo AFTER_RELOAD",
                "testMission call inspectSight", "wait 10", 'screenshot "screenshots/sight-restored.png"',
                "waitMsec 1800", "force_sight", "wait 30", 'screenshot "screenshots/sight-off.png"', "wait 10",
                # Save before the second pulse. Leave enough of the 100-point
                # reserve for the restored channel and its 500 ms release tail.
                "trigger gate", "testMission call setupDrain", "wait 20", "force_drain", "waitMsec 160",
                "saveGame academy_channel", "wait 30", "forceStop", "waitMsec 1000",
                "loadGame academy_channel", "wait 8", "echo CHANNEL_RESTORED", "waitMsec 600",
                "echo CHANNEL_RELEASE", "forceStop", "waitMsec 900", "quit"]
    if unit.exists() or cfg.exists():
        raise FileExistsError(unit)
    try:
        unit.write_text(UNIT, encoding="ascii")
        cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
        (PROFILE / (name + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", name, ["+exec", "configs/" + cfg.name],
                         180, visible=True, render_api="vulkan")
    finally:
        cfg.unlink(missing_ok=True)
        unit.unlink(missing_ok=True)
    states = re.findall(r"SIGHT_STATE (\d+) (\d+) (\d+)", log)
    print(states)
    check_projection()
    assert "Game Map Init SaveGame" in log
    assert len(states) >= 2 and len(set(states)) == 1 and states[0][-1] == "50"
    assert "SIGHT_STATE " in log.partition("AFTER_RELOAD")[2]
    channel, _, release = log.partition("CHANNEL_RESTORED")[2].partition("CHANNEL_RELEASE")
    ticks = re.findall(r"FORCE_DRAIN actor=player1 target=witness .* hp=(\d+) t=(\d+)", channel)
    print("restored channel", ticks)
    assert len(ticks) >= 2 and "FORCE_STOP actor=player1 power=drain" not in channel
    before_load, _, after_load = log.rpartition("Game Map Init SaveGame")
    pattern = r"FORCE_DRAIN actor=player1 target=witness .* hp=(\d+) t=(\d+)"
    saved = re.findall(pattern, before_load)
    resumed = re.findall(pattern, after_load)
    assert saved and resumed, (saved, resumed)
    samples = [(int(saved[0][0]), int(saved[0][1]))]
    samples.extend((int(hp), int(time)) for hp, time in resumed)
    assert len(samples) >= 6, samples
    for (hp, time), (new_hp, new_time) in zip(samples, samples[1:]):
        assert new_hp == hp + 4 and new_time - time == 208, samples
    stop = re.search(r"FORCE_STOP actor=player1 power=drain t=(\d+) energy=(\d+)", release)
    assert stop and int(stop[2]) > 0, release[-900:]
    # The saved activation costs one, then the restored beam drains every command.
    assert int(stop[2]) == 99 - (int(stop[1]) - samples[0][1]) // 16, samples
    assert "FORCE_DRAIN actor=" not in release.partition("FORCE_STOP actor=player1 power=drain")[2]
    restored = log.partition("AFTER_RELOAD")[2]
    assert "FORCE_START actor=player1" not in restored and "FORCE_STOP actor=player1 power=sight" in restored


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
