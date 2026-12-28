# Copyright (C) 2026 JKX
"""Exercise campaign gaze independently of weapon targeting on Pit and Yavin1b."""
import argparse
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


SCRIPT = """void lookStart() {
    $player1.setOrigin('ORIGIN');
    $player1.setViewAngles('0 90 0');
    $player1.setLinearVelocity('0 0 0');
}
void blockSight() {
    // A solid func_static blocks movement only. Add CONTENTS_OPAQUE for sight.
    entity wall = sys.getEntity("barrier");
    wall.setContents(3);
}
void lookSample() {
    entity item;
    entity enemy;
    string label = "none";
    if ($player1.getIntKey("lookItem")) {
        item = sys.getEntity("*" + ($player1.getIntKey("lookItem") & 4095));
        if (item) { label = item.getName(); }
    }
    if ($player1.getIntKey("lookEnemy")) {
        enemy = sys.getEntity("*" + ($player1.getIntKey("lookEnemy") & 4095));
        if (enemy) { label = label + "/" + enemy.getName(); }
    }
    sys.println("LOOK_SAMPLE " + label + " angles " + $player1.getKey("lastHeadAngles"));
}
"""


def run(q4, title):
    academy = title == "jk3"
    x, y, z = (294, -4843, 900) if academy else (800, -1220, -30)
    label = "look_" + title
    config = PROFILE / "jkx/configs"
    setup = config / (label + ".script")
    cfg = config / (label + ".cfg")
    commands = ["com_showFPS 1", "com_showLightCount 1", "developer 1", "com_skipLoadingContinue 1"]
    if academy:
        commands += ["devmap jk3/yavin1b", "waitMsec 9500",
                     f'spawn func_static name pad angle 0 origin "{x} {y} {z}" mins "-400 -400 -10" maxs "400 450 0" solid 1']
    else:
        commands += ["devmap jk2/pit", "waitMsec 1500", "remove tavion"]
    commands += ["god", "notarget", "pm_thirdPerson 1", "testWeaponScope weapon_bryar", "waitMsec 1000",
                 f"testMission call lookStart configs/{setup.name}", "waitMsec 1100",
                 f'spawn bacta name supply nodrop 1 origin "{x - 35} {y + 90} {z + 22}"',
                 f'spawn base_security_key name keycard nodrop 1 origin "{x + 40} {y + 124} {z + 22}"',
                 f'spawn bacta name reserved nodrop 1 spawnflags 4 origin "{x} {y + 62} {z + 22}"']
    sample = ["waitMsec 1500", "testMission call lookSample", "wait 4"]
    commands += sample
    commands += [f'spawn func_static name barrier solid 1 angle 0 origin "{x + 25} {y + 76} {z + 45}" '
                 'mins "-12 -3 -42" maxs "12 3 42"', "wait 4", "testMission call blockSight"]
    commands += sample
    actor = "academy_reborn" if academy else "reborn"
    commands += ["testWeaponScope weapon_saber",
                 f'spawn {actor} name foe team 1 passive 1 ignore_enemies 1 origin "{x - 90} {y + 80} {z + 4}"']
    commands += sample
    commands += ["remove foe", "remove supply", "remove keycard", "waitMsec 1000"]
    commands += sample
    # Give builds the same inv_*-only entries as a map transition. The
    # identical visible supply must lose eligibility after all five slots fill.
    commands += [f'spawn bacta name refill nodrop 1 origin "{x - 35} {y + 90} {z + 22}"']
    commands += sample
    commands += ["give inventory", "waitMsec 1000"] + sample + ["quit"]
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
                             240, visible=True)
        finally:
            cfg.unlink()
    finally:
        setup.unlink()
    samples = re.findall(r"^LOOK_SAMPLE (\S+) angles([^\r\n]*)", log, re.M)
    print(title, samples)
    if [name for name, _ in samples] != ["keycard", "supply", "none/foe", "none", "refill", "none"]:
        raise AssertionError((title, "look priority", samples))
    if not float(samples[0][1].split()[1]) < -5 < 5 < float(samples[1][1].split()[1]) or any(
            samples[index][1].strip() for index in (3, 5)):
        raise AssertionError((title, "relative look yaw and recovery", samples))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--title", choices=("jk2", "jk3"))
    args = parser.parse_args()
    for title in ([args.title] if args.title else ("jk2", "jk3")):
        run(args.q4, title)
