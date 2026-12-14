"""Check Academy inventory commands in the staged Yavin1b."""
import argparse
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run

UNIT = """
void prepareEquipment() {
    $player1.setHealth(50);
}
void inventorySample() {
    sys.println("EQUIP " + $player1.getHealth() + " b" + $player1.getKey("binoculars_active")
                + " g" + $player1.getKey("goggles_active") + " s" + $player1.getKey("sentry_count"));
}
"""


def run(q4):
    label = "academy-equipment"
    unit = PROFILE / "jkx/configs/academy_equipment.script"
    cfg = unit.with_suffix(".cfg")
    commands = ["developer 1", "cg_hudStyle classic", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "devmap jk3/yavin1b", "waitMsec 10000", "notarget", "give inventory",
                "testMission call prepareEquipment configs/" + unit.name, "wait 10"]
    for action in ("", "invnext", "invnext", "invnext"):
        if action:
            commands += [action, "wait 10"]
        commands += ["invuse", "wait 15", "testMission call inventorySample", "wait 10"]
    # The initial direction has no accepted footprint. Turn toward the flat ground,
    # then try the occupied spot again without consuming a second sentry.
    commands += ["setviewpos 294 -4843 510 270", "waitMsec 1200"]
    for _ in range(2):
        commands += ["invuse", "wait 15", "testMission call inventorySample", "wait 10"]
    commands += ["waitMsec 1200", "quit"]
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
    samples = re.findall(r"EQUIP (\d+)(?:\.0+)? b(\d*) g(\d*) s(\d+)", log)
    print(samples)
    if samples != [("50", "1", "0", "5"), ("75", "1", "0", "5"),
                   ("75", "0", "1", "5"), ("75", "0", "1", "5"),
                   ("75", "0", "1", "4"), ("75", "0", "1", "4")]:
        raise AssertionError(PROFILE / f"jkx/logs/{label}.log")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
