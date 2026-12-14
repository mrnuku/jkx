"""Stage-independent script probes for Academy campaign Force input."""
import argparse
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run

ACTOR = "q3_combat_actor_spawner_616_actor"
UNIT = """
void unlockPowers() {
    $player1.jkxSetActor("SET_FORCE_PROTECT_LEVEL", 3);
    $player1.jkxSetActor("SET_FORCE_ABSORB_LEVEL", 3);
    $player1.jkxSetActor("SET_FORCE_RAGE_LEVEL", 3);
    $player1.jkxSetActor("SET_FORCE_SIGHT_LEVEL", 3);
    $player1.jkxSetActor("SET_FORCE_DRAIN_LEVEL", 3);
    $player1.setKey("forcePower", "100");
    $player1.setHealth(100);
}
void forceSample() {
    sys.println("FORCE_SAMPLE hp=" + $player1.getHealth() + " energy=" + $player1.getKey("forcePower")
                + " recover=" + $player1.getKey("force_rage_recovery"));
}
"""


def run(q4):
    label = "academy-force"
    unit = PROFILE / "jkx/configs/academy_force.script"
    cfg = unit.with_suffix(".cfg")
    commands = ["developer 1", "g_debugWeapon 1", "com_showFPS 1", "com_showLightCount 1",
                "com_skipLoadingContinue 1", "devmap jk3/yavin1b", "waitMsec 10000", "notarget",
                "echo BEGIN_FORCE", "testMission call unlockPowers configs/" + unit.name, "wait 5",
                "force_protect", "wait 2", "force_absorb", "wait 2", "force_sight", "wait 2",
                "force_rage", "waitMsec 700", "testMission call forceSample",
                "testMission call unlockPowers", "wait 3", "force_rage", "wait 120",
                "testMission call forceSample", "force_rage", "wait 4", "force_rage", "wait 3",
                "testMission call forceSample", "wait 4", "quit"]
    if unit.exists() or cfg.exists():
        raise FileExistsError(unit)
    try:
        unit.write_text(UNIT, encoding="ascii")
        cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
        (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "openQ4-client_x64.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, ["+exec", "configs/" + cfg.name],
                         180, visible=True)
    finally:
        cfg.unlink(missing_ok=True)
        unit.unlink(missing_ok=True)
    segment = log.partition("BEGIN_FORCE")[2]
    print(*re.findall(r"FORCE_(?:START|STOP|SAMPLE) .*", segment), sep="\n")
    starts = re.findall(r"FORCE_START actor=player1 power=(\w+) rank=3 t=(\d+) until=(\d+) energy=(\d+)", segment)
    assert [(power, int(end) - int(now), int(energy)) for power, now, end, energy in starts] == [
        ("protect", 20000, 70), ("absorb", 20000, 40), ("sight", 20000, 20), ("rage", 5000, 50)]
    assert re.findall(r"FORCE_STOP actor=player1 power=(\w+)", segment) == ["protect", "absorb", "rage"]
    samples = re.findall(r"FORCE_SAMPLE hp=(\d+) energy=(\d+) recover=(\d*)", segment)
    assert len(samples) == 3 and samples[0][:2] == ("100", "20")
    assert int(samples[1][0]) < 100 and int(samples[2][2]) > int(starts[-1][1])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
