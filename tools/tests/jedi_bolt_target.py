# Copyright (C) 2026 JKX
"""Check a Jedi's reflected bolt against two grounded opponents in the staged Pit."""
import argparse
from pathlib import Path
import re
import sys

from pit_saber_exchange import battle_clock, pit_fixture_script


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    sys.path.insert(0, str(root / "tools/build"))
    from convert_kejim_campaign import native_run

    profile = root / ".tmp/jkx/test-profiles/charge-light"
    label = "pit-reflected-bolt"
    cfg = profile / "jkx/configs" / (label + ".cfg")
    log = profile / "jkx/logs" / (label + ".log")
    (profile / (label + "-process.log")).unlink(missing_ok=True)
    log.unlink(missing_ok=True)
    cfg.write_text("""devmap jk2/pit
waitMsec 1200
notarget
remove tavion
wait 2
spawn luke name luke origin "858 -1214 -31.75" health 10000 no_enemy_chase 1 no_ranged_fire 1 no_acrobatics 1
spawn luke name alternate origin "823 -1161 -31.75" health 10000 no_enemy_chase 1 no_ranged_fire 1 no_acrobatics 1
spawn desann name desann origin "860 -1092 -31.75" angle 270 health 10000 no_enemy_chase 1 no_ranged_fire 1 no_acrobatics 1 saber_defense 3 force_pull_level 0 force_grip_level 0 force_lightning_level 0
ai_debugActions desann
testMission call shoot
exec configs/duel_clock.cfg
""", encoding="ascii")
    script = """void shoot() {
    $luke.becomePassive(1);
    $alternate.becomePassive(1);
    $luke.disableMovement();
    $alternate.disableMovement();
    $luke.scriptedAnim("BOTH_STAND1", 0, 1, 0);
    $alternate.scriptedAnim("BOTH_STAND1", 0, 1, 0);
    $desann.setEnemy($luke);
    $desann.setKey("enemyCheckDebounceTime", "100000");
    sys.setSpawnArg("spawnclass", "rvTarget_LaunchProjectile");
    sys.setSpawnArg("name", "bolt_emitter");
    sys.setSpawnArg("def_projectile", "e11_bolt_projectile");
    entity emitter = sys.spawn("info_player_start");
    emitter.setAngles('0 90 0');
    float i;
    for (i = 0; i < 56; i++) {
        sys.wait(1);
        $desann.setEnemy($luke);
        if (i == 12) {
            $alternate.setOrigin('858 -1214 -31.75');
            $luke.setOrigin('823 -1161 -31.75');
        }
        if (i == 22) {
            $luke.setOrigin('858 -1214 -31.75');
            $alternate.setOrigin('826 -1218 -31.75');
            sys.setSpawnArg("name", "bolt_screen");
            sys.setSpawnArg("origin", "838 -1181 0");
            sys.setSpawnArg("mins", "-36 -4 -128");
            sys.setSpawnArg("maxs", "36 4 128");
            sys.setSpawnArg("solid", "1");
            entity screen = sys.spawn("func_static");
            screen.setContents(3);
            sys.println("BOLT_SCREEN");
        }
        if (i == 40) {
            $desann.setKey("saber_defense", "1");
        }
        if (i == 52) {
            $desann.setKey("saber_defense", "0");
        }
        emitter.setOrigin($desann.getOrigin() + '0 -64 40');
        sys.println("BOLT_SHOT hp=" + $desann.getHealth());
        emitter.activate($player1);
    }
    sys.wait(0.5);
    sys.println("BOLT_END hp=" + $desann.getHealth());
    sys.wait(1);
    sys.println("BOLT_TEST_DONE");
}
"""
    with pit_fixture_script(profile, False, [script]), battle_clock(
            True, cfg, log, "waitMsec 1000\ntestMission player1", re.compile(r"^FATAL:"), 65,
            re.compile(r"^BOLT_TEST_DONE")):
        native_run(root / ".install/jkx.exe", root / ".install", args.q4.resolve(), profile,
                   root / ".tmp/jkx/runtime-cache", label,
                   ["+set", "developer", "1", "+set", "d_saberBattleLog", "1", "+set", "com_skipLoadingContinue", "1",
                    "+set", "com_loadingContinueAutoAdvance", "1",
                    "+set", "r_mode", "-1", "+set", "r_windowWidth", "1920", "+set", "r_windowHeight", "1080",
                    "+exec", "configs/" + cfg.name], 300, visible=True)
    trace = log.read_text(errors="replace")
    if "\nBOLT_TEST_DONE" not in trace:
        raise RuntimeError("The bolt sequence did not finish")
    decisions = re.findall(r"^JEDI_BOLT_REFLECT .*?actor=desann rank=(\d) aimed=(\d) search=(\d) enemy=luke target=(\S+)", trace, re.M)
    for rank, aimed, search, name in [("3", "1", "0", "luke"), ("1", "0", "0", "bolt_emitter")]:
        count = decisions.count((rank, aimed, search, name))
        if not count:
            raise RuntimeError(f"Missing reflection rank={rank} search={search} target={name}: {decisions}")
        print(f"rank={rank} search={search} target={name} reflections={count}")
    candidates = []
    multiple = 0
    farther = 0
    for line in trace.splitlines():
        entry = re.match(r"SABER_REFLECT_CANDIDATE t=(\d+) actor=desann candidate=(\S+) distance=([\d.]+)", line)
        if entry:
            candidates.append((entry[1], entry[2], float(entry[3])))
        result = re.match(r"JEDI_BOLT_REFLECT t=(\d+) actor=desann .*search=1 enemy=luke target=(\S+)", line)
        if result:
            expected = candidates[-1][1] if candidates else "luke"
            if result[2] != expected or any(t != result[1] for t, _, _ in candidates):
                raise RuntimeError(f"Reflection chose {result[2]} from {candidates}")
            if len(candidates) > 1:
                multiple += 1
                farther += candidates[-1][2] > min(distance for _, _, distance in candidates)
            candidates.clear()
    if not farther:
        raise RuntimeError(f"No farther target selected in {multiple} multi-candidate searches")
    print(f"Multiple visible targets in {multiple} searches, farther target selected {farther} times")
    covered = trace.split("\nBOLT_SCREEN", 1)[1]
    results = re.findall(r"^JEDI_BOLT_REFLECT .*actor=desann rank=3 aimed=1 search=1 enemy=luke target=(\S+)", covered, re.M)
    if not results or set(results) != {"luke"}:
        raise RuntimeError(f"Unexpected cone targets behind the screen: {results}")
    print(f"Occluded alternate rejected in {len(results)} searches")
    for rank in (1, 3):
        failures = re.findall(rf"^JEDI_BOLT_NO_REFLECTION .*actor=desann rank={rank}$", trace, re.M)
        if not failures:
            raise RuntimeError(f"No observed failed interception at defense rank {rank}")
        print(f"rank={rank} declined reflections={len(failures)}")
    if any(rank == "0" for rank, _, _, _ in decisions):
        raise RuntimeError("Desann reflected a bolt with zero defense")
    shots = list(re.finditer(r"^BOLT_(?:SHOT|END) hp=([\d.]+)", trace, re.M))
    if len(shots) != 57:
        raise RuntimeError(f"Expected health before each bolt and after the last, got {len(shots)} samples")
    if float(shots[-1][1]) >= float(shots[52][1]) and "JEDI_BOLT_NO_REFLECTION " not in trace[shots[52].end():]:
        raise RuntimeError("None of the four rank-zero bolts reached Desann or his guard")
    for before, after in zip(shots, shots[1:]):
        if "JEDI_BOLT_NO_REFLECTION " in trace[before.end():after.start()] and before[1] != after[1]:
            raise RuntimeError("A bolt stopped by Desann's guard damaged him")


if __name__ == "__main__":
    main()
