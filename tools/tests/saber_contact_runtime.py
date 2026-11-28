#!/usr/bin/env python3
"""Capture player and NPC saber flesh contacts in the existing Pit test profile."""

from pathlib import Path
import argparse
import re
import sys


SCRIPT = '''void smokeSetup() {
    $tavion.remove();
    $player1.setOrigin( '800 -1220 -31.75' );
    $player1.setViewAngles( '0 90 0' );
    $player1.setHealth( 10000 );
    $player1.setKey( "saber_offense", "2" );
    sys.setSpawnArg( "name", "smoke_target" );
    sys.setSpawnArg( "origin", "800 -1170 -31.75" );
    sys.setSpawnArg( "health", "100000" );
    sys.setSpawnArg( "ignoreEnemies", "1" );
    sys.setSpawnArg( "action_rangedAttack", "0" );
    sys.setSpawnArg( "team", "1" );
    entity actor = sys.spawn( "stormtrooper" );
    actor.setAngles( '0 270 0' );
}
void smokePlayerResult() {
    sys.println( "SABER_SMOKE_TARGET_HEALTH " + $smoke_target.getHealth() );
    $smoke_target.remove();
}
void throwSetup() {
    $player1.setOrigin( '800 -1220 -31.75' );
    $player1.setViewAngles( '0 90 0' );
    $player1.setKey( "force_energy", "100" );
    sys.setSpawnArg( "name", "throw_target" );
    sys.setSpawnArg( "origin", "800 -1090 -31.75" );
    sys.setSpawnArg( "health", "10000" );
    sys.setSpawnArg( "ignoreEnemies", "1" );
    sys.setSpawnArg( "team", "1" );
    sys.spawn( "stormtrooper" );
}
void wetHilt() {
    sys.println("SABER_BEFORE_WATER " + $player1.getIntKey("saber_active"));
    sys.setSpawnArg("mins", "-12 -12 -12");
    sys.setSpawnArg("maxs", "12 12 12");
    sys.setSpawnArg("solid", "1");
    sys.setSpawnArg("origin", $player1.getVectorKey("saber_base"));
    entity pool = sys.spawn("func_static");
    pool.setContents(4);
    sys.wait(0.25);
    sys.println("SABER_IN_WATER " + $player1.getIntKey("saber_active"));
    pool.remove();
}
void smokeNPCSetup() {
    $player1.setOrigin( '800 -1220 -31.75' );
    $player1.setViewAngles( '0 90 0' );
    $player1.setHealth( 10000 );
    sys.setSpawnArg( "name", "smoke_attacker" );
    sys.setSpawnArg( "origin", "800 -1160 -31.75" );
    sys.setSpawnArg( "health", "10000" );
    sys.setSpawnArg( "force_grip_level", "0" );
    sys.setSpawnArg( "force_push_level", "0" );
    sys.setSpawnArg( "force_pull_level", "0" );
    entity actor = sys.spawn( "tavion" );
    actor.setAngles( '0 270 0' );
    actor.setEnemy( $player1 );
    actor.activate( $player1 );
    sys.println( "SABER_SMOKE_PLAYER_START " + $player1.getHealth() );
}
void smokeNPCResult() {
    sys.println( "SABER_SMOKE_PLAYER_HEALTH " + $player1.getHealth() );
}
'''


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    sys.path.insert(0, str(root / "tools/build"))
    from convert_kejim_campaign import native_run

    profile = root / ".tmp/jkx/test-profiles/charge-light"
    game = profile / "jkx"
    override = game / "maps/jk2/pit.script"
    if override.exists():
        raise RuntimeError(f"Refusing to replace an existing map override: {override}")
    override.parent.mkdir(parents=True, exist_ok=True)
    (game / "configs").mkdir(parents=True, exist_ok=True)
    for role, count in (("player", 6), ("npc", 12)):
        for index in range(count):
            (game / f"screenshots/saber-smoke-{role}-{index}.png").unlink(missing_ok=True)
    commands = [
        "devmap jk2/pit", "waitMsec 1200", "testMission call smokeSetup",
        "give all", "testWeaponScope weapon_saber", "pm_thirdPerson 1",
        "waitMsec 1000", "openq4_testInput 100 attack",
    ]
    for index in range(6):
        commands += ["waitMsec 120", f'screenshot "screenshots/saber-smoke-player-{index}.png"']
    commands += ["testMission call smokePlayerResult", "set d_saberBattleLog 1", "set com_fixedTic 1"]
    for rank in (1, 2, 3):
        commands += [f"echo THROW_CASE_{rank}", f"testMission call throwRank{rank}",
                     "wait 20", "openq4_testInput 1600 zoom aim throw_target joint thoracic",
                     "wait 105", "openq4_testInput 0", "wait 180", "remove throw_target",
                     f"echo THROW_END_{rank}"]
    commands += ["testMission call wetHilt", "wait 25", "set d_saberBattleLog 0",
                 "testWeaponScope weapon_bryar", "testMission call smokeNPCSetup"]
    for index in range(12):
        commands += ["waitMsec 400", f'screenshot "screenshots/saber-smoke-npc-{index}.png"']
    commands += ["wait 240", "testMission call smokeNPCResult", "waitMsec 100", "echo SABER_SMOKE_DONE"]
    label = "saber-smoke"
    (game / f"configs/{label}.cfg").write_text("\n".join(commands) + "\n", encoding="ascii")
    (profile / f"{label}-process.log").unlink(missing_ok=True)
    settings = {
        "r_mode": "-1", "r_windowWidth": "1920", "r_windowHeight": "1080",
        "r_borderless": "0", "r_borderlessDefaultMigrated": "1", "r_screen": "0",
        "r_screenFraction": "100", "developer": "1",
        "com_skipLoadingContinue": "1", "com_loadingContinueAutoAdvance": "1",
    }
    arguments = [part for key, value in settings.items() for part in ("+set", key, value)]
    try:
        ranks = "".join(f'void throwRank{rank}() {{ throwSetup(); $player1.setKey("saber_throw", "{rank}"); }}\n'
                        for rank in (1, 2, 3))
        override.write_text(SCRIPT + ranks, encoding="ascii")
        text = native_run(root / ".install/openQ4-client_x64.exe", root / ".install", args.q4.resolve(),
                          profile, root / ".tmp/jkx/runtime-cache", label,
                          arguments + ["+exec", f"configs/{label}.cfg"], 180)
    finally:
        override.unlink(missing_ok=True)
    if ("ERROR:" in text or "FATAL:" in text or "SABER_SMOKE_DONE" not in text
            or re.search(r"BSE:.*Invalid", text)):
        raise RuntimeError("Saber contact fixture failed; inspect saber-smoke.log")
    start = re.search(r"SABER_SMOKE_PLAYER_START\s+(-?\d+)", text)
    if start is None:
        raise RuntimeError("No initial player health recorded")
    for role, limit in (("TARGET", 100000), ("PLAYER", int(start[1]))):
        match = re.search(r"SABER_SMOKE_" + role + r"_HEALTH\s+(-?\d+)", text)
        if match is None or int(match[1]) >= limit:
            raise RuntimeError(f"No actual saber damage confirmed for {role}")
    if "JKX_DUELIST_HIT smoke_attacker player1" not in text:
        raise RuntimeError("The NPC did not confirm a saber damage hit")
    for rank in (1, 2, 3):
        trial = text.partition(f"THROW_CASE_{rank}")[2].partition(f"THROW_END_{rank}")[0]
        if (f"JKX_PLAYER_SABER_THROW rank={rank}" not in trial or "JKX_PLAYER_SABER_CATCH" not in trial
                or not re.search(r"SABER_PLAYER_FLIGHT .*baseDamage=10\.00", trial)
                or not re.search(r"SABER_PLAYER_FLIGHT .*baseDamage=0\.10", trial)):
            raise RuntimeError(f"Incomplete outbound/return flight at rank {rank}")
    if "JKX_DUELIST_HIT player1 throw_target" not in text:
        raise RuntimeError("No confirmed thrown blade damage on the posed target")
    if not re.search(r"^SABER_BEFORE_WATER 1", text, re.M) or not re.search(r"^SABER_IN_WATER 0", text, re.M):
        raise RuntimeError("Immersing the active player hilt did not switch it off")
    for role, count in (("player", 6), ("npc", 12)):
        for index in range(count):
            capture = game / f"screenshots/saber-smoke-{role}-{index}.png"
            if not capture.is_file() or capture.stat().st_size < 24:
                raise RuntimeError(f"Missing saber contact capture: {capture}")
    print("Player and NPC saber contacts caused damage; inspect captured smoke/sparks.")


if __name__ == "__main__":
    main()
