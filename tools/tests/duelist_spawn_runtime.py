"""Check Pit's duelist spawn health at each Outcast difficulty in one staged run."""

import argparse
from pathlib import Path
import re
import sys


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    ambush = parser.add_mutually_exclusive_group()
    ambush.add_argument("--ambush", action="store_true")
    ambush.add_argument("--ambush-pain", action="store_true")
    ambush.add_argument("--patrol", action="store_true")
    ambush.add_argument("--patrol-watch", action="store_true")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    sys.path.insert(0, str(root / "tools/build"))
    from convert_kejim_campaign import native_run

    profile = root / ".tmp/jkx/test-profiles/charge-light"
    game = profile / "jkx"
    script = game / "maps/jk2/pit.script"
    label = "duelist-spawn"
    commands = []
    for skill in range(3):
        commands.extend([f"g_skill {skill}", "devmap jk2/pit", "waitMsec 500",
                         "testMission call spawnDuelists", "waitMsec 200", "testMission call reportHealth",
                         "waitMsec 100"])
    if args.ambush or args.ambush_pain:
        release = "testMission call hurtAmbusher" if args.ambush_pain else "notarget"
        commands = ["g_skill 1", "developer 1", "devmap jk2/pit", "waitMsec 500", "notarget",
                    "testMission call spawnAmbush", "waitMsec 50", "ai_debugActions test_ambush", "waitMsec 350", "testMission call reportAmbush",
                    "testMission call moveUnderAmbush", "waitMsec 400", "testMission call reportAmbush", "waitMsec 100",
                    release, "waitMsec 160", "testMission call reportAmbush",
                    "waitMsec 1600", "testMission call reportAmbush", "waitMsec 100"]
    if args.patrol or args.patrol_watch:
        final_step = "waitMsec 24000" if args.patrol_watch else "testMission call approachPatrol"
        commands = ["g_skill 1", "developer 1", "devmap jk2/pit", "waitMsec 400", "god",
                    "testMission call setupPatrol", "waitMsec 800", "testMission call reportPatrol",
                    "waitMsec 5200", "testMission call reportPatrol", "waitMsec 100",
                    final_step, "waitMsec 500", "testMission call reportPatrol", "waitMsec 100"]
    (game / "configs" / f"{label}.cfg").write_text("\n".join(commands) + "\n", encoding="ascii")
    (profile / f"{label}-process.log").unlink(missing_ok=True)
    with script.open("x", encoding="ascii") as output:
        output.write('''void setupPatrol() {
    $tavion.remove();
    $player1.setOrigin('600 -1220 -31');
    sys.setSpawnArg("name", "patroller");
    sys.setSpawnArg("origin", "895 -1220 -31");
    sys.setSpawnArg("angle", "180");
    sys.spawn("reborn");
}
void reportPatrol() {
    float acquired = ($patroller.getEnemy() == $player1);
    sys.println("JEDI_PATROL enemy=" + acquired + " watch=" + $patroller.getKey("watchTime") + " count=" + $patroller.getKey("investigateCount") + " blade=" + $patroller.getKey("saber_active"));
}
void approachPatrol() {
    $player1.setOrigin('785 -1220 -31');
}
void spawnAmbush() {
    sys.setSpawnArg("name", "test_ambush");
    sys.setSpawnArg("origin", "800 -1220 96");
    sys.setSpawnArg("spawnflags", "16");
    sys.spawn("reborn");
}
void moveUnderAmbush() {
    $player1.setOrigin('830 -1220 -31');
}
void hurtAmbusher() {
    sys.radiusDamage($test_ambush.getOrigin() + '0 0 20', $player1, $player1, $player1, "damage_saber_1", 0.5);
}
void reportAmbush() {
    sys.println("DUELIST_AMBUSH " + $test_ambush.getOrigin() + " waiting=" + $test_ambush.getKey("ambushMoveType") + " delay=" + $test_ambush.getKey("attackDelay") + " slow=" + $test_ambush.getKey("slowMoFall") + " health=" + $test_ambush.getHealth());
}
void spawnDuelists() {
    sys.setSpawnArg("name", "test_luke");
    sys.setSpawnArg("origin", "800 -1220 -31.75");
    sys.spawn("luke");
    sys.setSpawnArg("name", "test_override");
    sys.setSpawnArg("map_health", "71");
    sys.setSpawnArg("origin", "900 -1220 -31.75");
    sys.spawn("tavion");
    sys.setSpawnArg("name", "test_desann");
    sys.setSpawnArg("origin", "900 -1340 -31.75");
    sys.spawn("desann");
    sys.setSpawnArg("name", "test_reborn");
    sys.setSpawnArg("origin", "800 -1340 -31.75");
    sys.spawn("reborn");
}
void reportHealth() {
    sys.println("DUELIST_HEALTH " + $tavion.getHealth() + " " + $test_luke.getHealth() + " " + $test_override.getHealth() + " " + $test_desann.getHealth() + " " + $test_reborn.getHealth());
}
''')
    try:
        log = native_run(root / ".install/openQ4-client_x64.exe", root / ".install", args.q4.resolve(),
                         profile, root / ".tmp/jkx/runtime-cache", label,
                         ["+set", "com_skipLoadingContinue", "1", "+set", "com_loadingContinueAutoAdvance", "1",
                          "+set", "r_mode", "-1", "+set", "r_windowWidth", "1920", "+set", "r_windowHeight", "1080",
                          "+exec", f"configs/{label}.cfg"], 180, visible=True)
    finally:
        script.unlink()
    if args.patrol or args.patrol_watch:
        samples = re.findall(r"^JEDI_PATROL enemy=(\d+) watch=(\d*) count=(\d*) blade=(\d*)", log, re.M)
        if len(samples) != 3 or not samples[0][1] or samples[0][0] != "0" or samples[0][2] not in ("", "0"):
            raise RuntimeError(f"Patrolling Reborn skipped the first watch interval: {samples}")
        if samples[1][0] != "0" or samples[1][2:] != ("1", "1") or samples[2][0] != "1":
            raise RuntimeError(f"Missing investigation, blade extension or close acquisition: {samples}")
        if args.patrol_watch and samples[2][2] != "3":
            raise RuntimeError(f"Stationary player acquired outside the third investigation: {samples}")
        print(samples)
        return
    if args.ambush or args.ambush_pain:
        samples = re.findall(r"^DUELIST_AMBUSH (.*?) waiting=(\d*) delay=(\d*) slow=(\d*) health=(\d+)", log, re.M)
        if len(samples) != 4 or not samples[0][1] or samples[1][:2] != samples[0][:2]:
            raise RuntimeError(f"Ceiling position lost or notarget ignored: {samples}")
        z = [float(sample[0].split()[2]) for sample in samples]
        if samples[2][1] or not z[3] < z[2] < z[1]:
            raise RuntimeError(f"Ambusher did not release and descend: {samples}")
        if args.ambush_pain:
            if samples[2][2] or samples[2][3] == "1" or int(samples[2][4]) >= int(samples[1][4]):
                raise RuntimeError(f"Damage failed to release the ambusher with ordinary gravity: {samples}")
            if not re.search(r"^DUEL_AMBUSH_PAIN actor=test_ambush damage=[1-9]\d* legs=1 torso=1$", log, re.M):
                raise RuntimeError("Both channels should still be clinging when this damage arrives")
        elif not samples[2][2] or samples[2][3] != "1":
            raise RuntimeError(f"Sight release omitted its delay or slow fall: {samples}")
        for clip in ("BOTH_CEILING_CLING", "BOTH_CEILING_DROP"):
            if f"JKX_DUELIST test_ambush {clip} " not in log:
                raise RuntimeError(f"Missing animation {clip}")
        print(samples)
        return
    rows = [tuple(map(int, row)) for row in re.findall(r"(?m)^DUELIST_HEALTH (\d+) (\d+) (\d+) (\d+) (\d+)", log)]
    expected = [(300, 200, 71, 500, 40), (375, 250, 71, 625, 40), (450, 300, 71, 750, 40)]
    if rows != expected:
        raise RuntimeError(f"Expected {expected}, observed {rows}")
    print(rows)


if __name__ == "__main__":
    main()
