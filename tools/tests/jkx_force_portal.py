"""Exercise Academy actor override, Sight and restoration in the two-area saber_return_portal fixture."""
from jkx_academy_force import PROFILE, ROOT, RUNTIME, Path, argparse, native_run, re

UNIT = """
void setupSight() {
    $player1.setKey("title", "jk3");
    $player1.setKey("force_sight_level", "3");
    $player1.setKey("force_protect_level", "3");
    $player1.setKey("forcePower","100");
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
    for case in ("closed", "active", "restored", "off"):
        path = PROFILE / "jkx/screenshots" / f"sight-{case}.png"
        with Image.open(path) as frame:
            w, h = frame.size
            body = frame.convert("RGB").crop((w * 46 // 100, h * 54 // 100, w * 54 // 100, h * 65 // 100))
            counts[case] = sum(r > 18 and r > 2 * max(b, g) for r, g, b in (body.get_flattened_data() if hasattr(body, "get_flattened_data") else body.getdata()))
    print("Sight pixels", counts)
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
                "setviewpos -160 0 72 5 0 0", "wait 60", "testMission witness",
                'screenshot "screenshots/sight-open.png"', "trigger gate", "wait 35",
                'screenshot "screenshots/sight-closed.png"', "force_protect", "wait 4", "force_sight", "wait 35",
                "testMission call inspectSight", "wait 24", 'screenshot "screenshots/sight-active.png"',
                "saveGame academy_sight", "wait 30", "waitMsec 1800", "force_sight", "wait 15",
                "echo BEFORE_RELOAD", "loadGame academy_sight", "wait 65", "echo AFTER_RELOAD",
                "testMission call inspectSight", "wait 10", 'screenshot "screenshots/sight-restored.png"',
                "waitMsec 1800", "force_sight", "wait 30", 'screenshot "screenshots/sight-off.png"', "wait 10",
                "trigger gate", "testMission call setupDrain", "wait 20", "force_drain", "waitMsec 420",
                "saveGame academy_channel", "wait 30", "forceStop", "waitMsec 1000",
                "loadGame academy_channel", "wait 15", "echo CHANNEL_RESTORED", "waitMsec 1500",
                "echo CHANNEL_RELEASE", "forceStop", "waitMsec 900", "quit"]
    if unit.exists() or cfg.exists():
        raise FileExistsError(unit)
    try:
        unit.write_text(UNIT, encoding="ascii")
        cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
        (PROFILE / (name + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "openQ4-client_x64.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", name, ["+exec", "configs/" + cfg.name],
                         180, visible=True)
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
    assert len(ticks) >= 5 and "FORCE_STOP actor=player1 power=drain" not in channel
    samples = [(int(hp), int(time)) for hp, time in ticks]
    for (hp, time), (new_hp, new_time) in zip(samples, samples[1:]):
        assert new_hp == hp + 4 and 200 <= new_time - time < 225
    assert "FORCE_STOP actor=player1 power=drain" in release
    assert "FORCE_DRAIN actor=" not in release.partition("FORCE_STOP actor=player1 power=drain")[2]
    restored = log.partition("AFTER_RELOAD")[2]
    assert "FORCE_START actor=player1" not in restored and "FORCE_STOP actor=player1 power=sight" in restored


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
