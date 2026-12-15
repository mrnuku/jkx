"""Exercise native Use and driver handoff on the isolated Academy course."""
import argparse
import re
from pathlib import Path

from jkx_academy_force import PROFILE, ROOT, RUNTIME, native_run

FAMILIES = {
    "legacy": ("misc_atst_drivable", 40),
    "academy": ("academy_atst_drivable", 40),
    "walker": ("atst_vehicle", 80),
    "speeder": ("swoop", 24),
    "animal": ("tauntaun", 16),
}


def run(q4, family, restore):
    profile, radius = FAMILIES[family]
    label = "vehicle-course-" + family
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    title = "jk2" if family == "legacy" else "jk3"
    legacy = family in {"legacy", "academy"}
    entity = profile if legacy else "jk3_vehicle_" + profile
    spawn = f"spawn {entity} name ride"
    angles = "32 0 0" if family == "speeder" else "0"
    commands = ["developer 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                f"devmap {title}/vehicle_course", "waitMsec 1200",
                f'{spawn} angle 0 origin "-2500 -768 3" trace_vehicle 1 neverDormant 1 focusLength_enter 80',
                "waitMsec 450", f"setviewpos {-2500-radius-28} -768 72 {angles}",
                "waitMsec 400", "openq4_viewReport",
                "openq4_testInput 160 use", "waitMsec 500", "openq4_viewReport",
                "openq4_testInput 2400 run forward 127", "waitMsec 2600", "openq4_viewReport",
                "openq4_testInput 100 jump", "waitMsec 800", "openq4_viewReport", "quit"]
    if restore:
        at = commands.index("waitMsec 2600")
        commands[at:at+1] = ["waitMsec 1400", "saveGame course_driver", "wait 15",
                              "loadGame course_driver", "wait 3", "openq4_testInput 1000 run forward 127", "waitMsec 1200"]
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands) + "\n")
    try:
        (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "openQ4-client_x64.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, ["+exec", "configs/" + cfg.name],
                         120, visible=True)
    finally:
        cfg.unlink()
    reports = re.findall(r"openq4_viewReport: \d+ origin ([-\d.]+).*? vehicle (\d+)", log)
    if [v for _, v in reports] != ["0", "1", "1", "0"]:
        raise RuntimeError(f"Unexpected seat sequence {reports}")
    if restore and not re.search(r"loading a v\d+ savegame", log):
        raise RuntimeError("Driver reload did not run")
    if float(reports[2][0]) - float(reports[1][0]) < 200:
        raise RuntimeError(f"No forward travel {reports}")
    if legacy and not restore and not 300 <= float(reports[2][0]) - float(reports[1][0]) <= 360:
        raise RuntimeError(f"Check walker run-start displacement {reports}")
    if family == "speeder" and not restore:
        cruise = [float(z) for z in re.findall(r"^drive \d+ ride speed=900\.0 origin=\S+ \S+ (\S+)", log, re.M)]
        if len(cruise) < 3 or min(cruise) <= 0 or max(cruise) - min(cruise) > 2:
            raise RuntimeError(f"Unstable flat-lane hover {cruise}")
    print(family, [line for line in log.splitlines() if "openq4_viewReport:" in line or "mount " in line][-6:])
    if not re.search(r"mount \d+ ride driver ", log) or not re.search(r"mount \d+ ride released force=0", log):
        raise RuntimeError(f"Check {label}.log")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--family", choices=FAMILIES, default="walker")
    parser.add_argument("--restore", action="store_true")
    args = parser.parse_args()
    run(args.q4, args.family, args.restore)
