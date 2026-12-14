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
    parser.add_argument("--exercise", action="store_true", help="Observe the automatic help sequence")
    parser.add_argument("--trees", choices=("runner", "saber"), help="Trigger runners or attack the damage brushes")
    args = parser.parse_args()
    unit = PROFILE / "jkx/configs/check_rosh.script"
    cfg = unit.with_suffix(".cfg")
    if unit.exists() or cfg.exists():
        raise FileExistsError(unit)
    commands = ["developer 1; com_showFPS 1; com_showLightCount 1", "com_skipLoadingContinue 1", "devmap jk3/yavin1b", "waitMsec 3200",
                "testMission " + ACTOR, "testMission call inspectCompanion configs/check_rosh.script",
                "wait 15", "saveGame rosh_check", "wait 30", "loadGame rosh_check", "waitMsec 2000",
                "testMission " + ACTOR, "testMission call inspectCompanion", "wait 15"]
    if args.exercise or args.trees:
        # The authored player trigger starts roshhelp. Firing the runner a second time hides regressions.
        commands = commands[:3] + ["waitMsec 3200", "testMission " + ACTOR, "waitMsec 10400",
                                  "testMission " + ACTOR, "waitMsec 18600", "testMission " + ACTOR]
    if args.trees:
        commands += [f"testMission q3_fx_{i}" for i in (570, 618, 10, 591)]
        path = "testMission path " + ACTOR + " q3_navgoal_100"
        for runner, tree, brush, viewpoint in ((328, 327, 329, "1182 -3648 315 47 180 0"),
                                               (325, 115, 326, "-1552 1624 570 30 90 0")):
            mover = f"testMission q3_mover_{tree}"
            target = f"testMission q3_breakable_{brush}"
            commands += [mover, target]
            if tree == 327:
                commands.append(path)
            if args.trees == "runner":
                commands.append(f"trigger q3_runner_{runner}")
            else:
                commands += ["setviewpos " + viewpoint, "waitMsec 550", "getviewpos",
                             "openq4_testInput 1900 attack", "waitMsec 2000", "openq4_testInput 0"]
                if tree == 327:
                    # Clear the landing lane after the swing so the player hull cannot pin Rosh on the bank.
                    commands += ["openq4_testInput 1100 left 127 back 127", "waitMsec 1300", "openq4_testInput 0", "getviewpos"]
            commands += ["waitMsec 2600", mover, target]
            if tree == 327:
                commands += [path, "waitMsec 5000", "testMission " + ACTOR, "testMission q3_usable_324"]
        commands += ["saveGame yavin_tree_check", "wait 30", "loadGame yavin_tree_check", "waitMsec 1800",
                     "testMission q3_mover_327", "testMission q3_mover_115", "testMission " + ACTOR]
    commands += ["echo ROSH_CHECK_END", "quit", ""]
    label = "yavin-companion" + ("-" + args.trees if args.trees else "")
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
        if "ROSH_CHECK_END" not in log:
            raise RuntimeError("Incomplete companion session")
        if not (args.exercise or args.trees) and log.count("ROSH_STATE npc_roshFollow bryar 1 1") != 2:
            raise RuntimeError("Missing Rosh state before or after restore")
        if args.exercise or args.trees:
            positions = re.findall(r"testMission: name=" + ACTOR + r".*?origin=\(([^)]+)\)", log)
            # Speech samples both channels during the actual line. The later mission
            # inspection can already see idle after the help animation finishes.
            help_pose = re.search(
                rf"^(?:testMissionAnim: name={ACTOR} .*legsClip=BOTH_CIN_46 torsoClip=BOTH_CIN_46|"
                rf"JKX_FACE {ACTOR} \d+ [\d.]+ BOTH_CIN_46 BOTH_CIN_46 \|)", log, re.M)
            if not help_pose or len(positions) < 3:
                raise RuntimeError("Missing Academy help pose")
            if float(positions[2].split()[0]) <= float(positions[0].split()[0]) + 32:
                raise RuntimeError("Rosh did not start moving toward wp_rosh1")
        if args.trees:
            for tree, expected in ((327, "-77 0 0"), (115, "-77 -45 0")):
                angles = re.findall(rf"testMissionAxis: name=q3_mover_{tree} angles=\(([^)]+)\)", log)
                print(tree, angles)
                if len(angles) != 3 or angles[1:] != [expected, expected] or angles[0] == expected:
                    raise RuntimeError("Tree rotation or persistence failed")
            if args.trees == "saber":
                for brush in (329, 326):
                    if not re.search(rf"testMission: name=q3_breakable_{brush} health=-?\d+ hidden=1 contents=0", log):
                        raise RuntimeError(f"Saber did not remove {brush}")
            if "JKX_NAVGOAL_UNREACHED" in log or "testMissionPath: blocked" not in log or len(positions) != 5:
                raise RuntimeError("Check tree route and script completion")
            if abs(float(positions[3].split()[0]) - 1296) > 64:
                raise RuntimeError("Rosh did not cross the activated bridge")
        if "ERROR:" in log or re.search(r"JKX_(BLASTER_UNAVAILABLE|VIEW_TARGET_INVALID|ACTOR_SET_UNSUPPORTED)", log):
            raise RuntimeError("Review companion script diagnostics")
    finally:
        cfg.unlink(missing_ok=True)
        unit.unlink(missing_ok=True)


if __name__ == "__main__":
    main()
