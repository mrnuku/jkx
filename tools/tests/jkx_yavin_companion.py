"""Exercise the actual Academy companion spawner, script state and restoration in the staged map."""
import argparse
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_yavin import PROFILE, RUNTIME, native_run

ACTOR = "q3_combat_actor_spawner_616_actor"
UNIT = """
void inspectCompanion() {
    entity actor = sys.getEntity("q3_combat_actor_spawner_616_actor");
    if ( actor == $null_entity ) { return; }
    sys.println("ROSH_STATE " + actor.getKey("source_targetname") + " " + actor.getKey("weapon_attack")
                + " " + actor.getKey("force_pull_level") + " " + actor.getKey("no_impact_damage"));
}
"""


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--exercise", action="store_true", help="Direct runner diagnostic only")
    args = parser.parse_args()
    unit = PROFILE / "jkx/configs/check_rosh.script"
    cfg = unit.with_suffix(".cfg")
    if unit.exists() or cfg.exists():
        raise FileExistsError(unit)
    commands = ["developer 1", "com_skipLoadingContinue 1", "devmap jk3/yavin1b", "waitMsec 3200",
                "testMission " + ACTOR, "testMission call inspectCompanion configs/check_rosh.script",
                "wait 15", "saveGame rosh_check", "wait 30", "loadGame rosh_check", "waitMsec 2000",
                "testMission " + ACTOR, "testMission call inspectCompanion", "wait 15"]
    if args.exercise:
        commands += ["trigger q3_runner_94", "waitMsec 18000", "testMission " + ACTOR, "waitMsec 11000",
                     "testMission " + ACTOR]
    commands += ["echo ROSH_CHECK_END", "quit", ""]
    label = "yavin-companion"
    try:
        unit.write_text(UNIT, encoding="ascii")
        cfg.write_text("\n".join(commands), encoding="ascii")
        (PROFILE / f"{label}-process.log").unlink(missing_ok=True)
        log = native_run(RUNTIME / "openQ4-client_x64.exe", RUNTIME, args.q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, ["+exec", "configs/" + cfg.name],
                         180, cinematics=True, visible=True)
        print(PROFILE / f"jkx/logs/{label}.log")
        for line in log.splitlines():
            if "ROSH_STATE" in line or "testMission: name=" + ACTOR in line:
                print(line)
        if log.count("ROSH_STATE npc_roshFollow bryar 1 1") != 2 or "ROSH_CHECK_END" not in log:
            raise RuntimeError("Missing Rosh state before or after restore")
        if args.exercise:
            positions = re.findall(r"testMission: name=" + ACTOR + r".*?origin=\(([^)]+)\)", log)
            if "legsClip=BOTH_CIN_46 torsoClip=BOTH_CIN_46" not in log or len(positions) < 4:
                raise RuntimeError("Missing Academy help pose")
            if float(positions[-1].split()[0]) <= float(positions[0].split()[0]) + 32:
                raise RuntimeError("Rosh did not start moving toward wp_rosh1")
        if "ERROR:" in log or re.search(r"JKX_(BLASTER_UNAVAILABLE|VIEW_TARGET_INVALID|ACTOR_SET_UNSUPPORTED)", log):
            raise RuntimeError("Review companion script diagnostics")
    finally:
        cfg.unlink(missing_ok=True)
        unit.unlink(missing_ok=True)


if __name__ == "__main__":
    main()
