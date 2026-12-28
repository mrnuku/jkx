# Copyright (C) 2026 JKX
"""Check Academy activation inside an actual paired saber contest."""
from jkx_academy_force import PROFILE, ROOT, RUNTIME, Path, argparse, native_run, re

UNIT = """
void positionPlayer() {
    $player1.setKey("title", "jk3");
    $player1.setOrigin('800 -1220 -31.75');
    $player1.setViewAngles('0 90 0');
    $player1.setKey("force_protect_level", "1");
    $player1.setKey("force_absorb_level", "2");
    $player1.setKey("force_sight_level", "3");
    $player1.setKey("forcePower", "100");
}
void refillRage() {
    $player1.setKey("force_rage_level", "1");
    $player1.setKey("forcePower", "100");
}
void targetPlayer() {
    entity other = sys.getEntity("opponent");
    other.setEnemy($player1);
    other.setKey("saber_active","1");
}
"""


def run(q4):
    name = "academy-lock"
    unit = PROFILE / "jkx/configs/academy_lock.script"
    cfg = unit.with_suffix(".cfg")
    commands = ["developer 1", "g_debugWeapon 1", "com_showFPS 1", "com_showLightCount 1",
                "com_skipLoadingContinue 1", "d_saberBattleLog 1", "devmap jk2/pit", "remove tavion",
                "give all", "testWeaponScope weapon_saber", "waitMsec 2200",
                "notarget",
                'spawn tavion name opponent origin "800 -1168 -31.75" angle 270 locked_enemy 1',
                "waitMsec 1200", "testMission call positionPlayer configs/" + unit.name, "waitMsec 80",
                "notarget", "testMission call targetPlayer", "waitMsec 32",
                "testHitMaterials player1 saberLock opponent", "waitMsec 48",
                "force_protect", "waitMsec 48", "force_absorb", "waitMsec 48", "force_sight",
                "waitMsec 48", "testMission call refillRage", "waitMsec 96", "force_rage", "waitMsec 240", "quit"]
    if unit.exists() or cfg.exists():
        raise FileExistsError(unit)
    try:
        unit.write_text(UNIT, encoding="ascii")
        cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
        (PROFILE / (name + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", name, ["+exec", "configs/" + cfg.name],
                         180, visible=True)
    finally:
        cfg.unlink(missing_ok=True)
        unit.unlink(missing_ok=True)
    assert "TEST_SABER_LOCK entered=1" in log
    contest = log.partition("TEST_SABER_LOCK entered=1")[2]
    casts = re.findall(r"FORCE_START actor=player1 power=(\w+) rank=(\d+) t=(\d+)", contest)
    ticks = re.findall(r"SABER_LOCK_TICK t=(\d+) actor=player1 peer=opponent frame=\d+ end=(\d+)", contest)
    print("Paired casts", casts, "ticks", len(ticks))
    assert [(power, rank) for power, rank, _ in casts] == [("protect", "1"), ("absorb", "2"), ("sight", "3"), ("rage", "1")]
    assert "SABER_LOCK_INTERRUPTED" not in contest
    poses = re.findall(r"SABER_POSE t=\d+ actor=player1 .*?torso=(\w+).*?legs=(\w+)", contest)
    assert poses and all(torso == legs == "BOTH_BF2LOCK" for torso, legs in poses), poses
    assert ticks and len({end for _, end in ticks}) == 1
    assert int(ticks[0][0]) <= int(casts[0][2]) and int(ticks[-1][0]) >= int(casts[-1][2]) + 100


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
