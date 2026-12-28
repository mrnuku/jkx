# Copyright (C) 2026 JKX
"""Stage-independent script probes for Academy campaign Force input."""
import argparse
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run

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
void prepareHeal() {
    $player1.setHealth(25);
    $player1.setKey("forcePower", "100");
    $player1.jkxSetActor("SET_FORCE_HEAL_LEVEL", 3);
}
void holdForcePose() {
    unlockPowers();
    prepareHeal();
    if (!$player1.jkxPlayUpperAnim("BOTH_PLAYER_PA_1") || !$player1.jkxHoldUpperAnim()) { return; }
    sys.println("FORCE_LOCK_HELD");
}
void releaseForcePose() {
    if ($player1.getFloatKey("anim_hold_until") != -1 || $player1.getHealth() != 25
        || $player1.getFloatKey("forcePower") != 100 || $player1.getFloatKey("force_heal_remaining")
        || $player1.getFloatKey("force_sight_until") || $player1.getFloatKey("force_protect_until")) { return; }
    if ($player1.jkxSetActor("SET_ANIM_HOLDTIME_UPPER", 0)) { sys.println("FORCE_LOCK_RELEASED"); }
}
void prepareGrab() {
    $player1.setKey("saber_active", "1");
    $player1.setKey("forcePower", "100");
    $player1.jkxSetActor("SET_FORCE_DRAIN_LEVEL", 1);
}
void duelSetup() {
    entity hunter = sys.getEntity("hunter");
    hunter.setHealth(200);
    hunter.setEnemy($player1);
}
void prepareLightning() {
    $player1.setKey("force_lightning_level", "3");
    $player1.setKey("forcePower", "100");
}
void sampleGuard() {
    entity target = sys.getEntity("guard");
    sys.println("GUARD_RESERVE " + target.getIntKey("forcePower"));
}
void drainSetup() {
    $player1.setHealth(60);
    $player1.setKey("forcePower", "100");
}
void sampleDrain() {
    sys.println("DRAIN_SAMPLE " + $player1.getIntKey("forcePower") + " " +
        $player1.getIntKey("force_drain_until") + " " + $player1.getIntKey("saber_active"));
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
    commands = ["developer 1", "g_skill 1", "g_debugWeapon 1", "com_showFPS 1", "com_showLightCount 1",
                "com_skipLoadingContinue 1", "devmap jk3/yavin1b", "waitMsec 10000", "notarget",
                "testMission call holdForcePose configs/" + unit.name, "wait 4",
                "force_sight", "wait 3", "force_protect", "wait 3", "force heal", "wait 3",
                "testMission call releaseForcePose", "wait 4",
                "echo BEGIN_FORCE", "testMission call unlockPowers", "wait 5",
                "force_protect", "wait 2", "force_absorb", "wait 2", "force_sight", "wait 2",
                "force_rage", "waitMsec 700", "testMission call forceSample",
                "testMission call unlockPowers", "wait 3", "force_rage", "wait 120",
                "testMission call forceSample", "force_rage", "wait 4", "force_rage", "wait 3",
                "testMission call forceSample", "wait 4", "echo BEGIN_DRAIN",
                'spawn func_static name floor_probe angle 0 origin "294 -4843 900" mins "-1200 -1200 -10" maxs "1200 1700 0" solid 1',
                'spawn rosh_penin_noforce name victim team 1 ignore_enemies 1 health 500 origin "485 -4843 905" angle 180 passive 1 neverDormant 1 forcePower 8',
                'spawn rosh_penin_noforce name guard title jk3 team 1 ignore_enemies 1 health 500 origin "485 -4143 905" angle 180 passive 1 neverDormant 1 force_protect_level 3 force_protect_until 60000 force_absorb_level 3 force_absorb_until 60000 forcePower 30',
                "wait 5", "damage guard 20 damage_tower_crush", "wait 3", "testMission guard",
                "damage guard 10 damage_force_lightning", "wait 3", "testMission guard",
                "damage guard 20 noghri_gas_damage", "wait 3", "testMission guard", "testMission call sampleGuard",
                "setviewpos 294 -4143 978 3 0 0", "wait 45", "testMission call prepareLightning", "wait 4",
                "d_saberBattleLog 1", "openq4_testInput 80 forcelightning aim guard", "waitMsec 800",
                "openq4_testInput 0", "d_saberBattleLog 0", "testMission guard", "testMission call sampleGuard",
                "wait 4", "remove guard",
                "setviewpos 294 -4843 978 3 0 0", "wait 45", "testMission call drainSetup", "wait 4",
                "force_drain", "waitMsec 320", "testMission call sampleDrain", "waitMsec 420", "forceStop",
                "waitMsec 1600", "testMission victim", "echo BEGIN_GRAB", "waitMsec 1300",
                "give all", "testWeaponScope weapon_saber", "setviewpos 437 -4843 978 15 0 0",
                "waitMsec 800", "testMission call prepareGrab", "wait 4",
                "force_drain", "waitMsec 320", "testMission call sampleDrain", "waitMsec 880", "forceStop",
                "waitMsec 1600", "echo BEGIN_HEAL",
                "testMission call prepareHeal", "waitMsec 120", "force heal", "waitMsec 2400", "testMission call forceSample",
                "wait 5", "echo BEGIN_COUNTER",
                "setviewpos 294 -3950 978 3 0 0", "testMission call unlockPowers",
                'spawn academy_reborn name counter title jk3 team 1 health 500 origin "485 -3950 905" angle 180 neverDormant 1 force_push_level 3 evasion 10',
                "waitMsec 800", "force_drain", "waitMsec 1100", "forceStop", "remove counter", "echo BEGIN_HUNTER",
                "notarget", "god", "setviewpos 294 -4450 978 0 0 0",
                'spawn academy_reborn name hunter team 1 health 500 origin "780 -4450 905" angle 180 locked_enemy 1 neverDormant 1 force_protect_level 3 force_absorb_level 3 force_rage_level 3 force_drain_level 3',
                "wait 5", "testMission call duelSetup", "waitMsec 6000", "testMission hunter", "quit"]
    if unit.exists() or cfg.exists():
        raise FileExistsError(unit)
    try:
        unit.write_text(UNIT, encoding="ascii")
        cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
        (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, ["+exec", "configs/" + cfg.name],
                         180, visible=True, render_api="vulkan")
    finally:
        cfg.unlink(missing_ok=True)
        unit.unlink(missing_ok=True)
    locked, _, segment = log.partition("BEGIN_FORCE")
    if ("FORCE_LOCK_HELD" not in locked or "FORCE_LOCK_RELEASED" not in locked
            or "FORCE_START actor=player1" in locked.partition("FORCE_LOCK_HELD")[2]):
        raise RuntimeError("Protected Academy torso pose did not block a fresh Force activation")
    segment, _, drain = segment.partition("BEGIN_DRAIN")
    print(*re.findall(r"FORCE_(?:START|STOP|SAMPLE) .*", segment), sep="\n")
    starts = re.findall(r"FORCE_START actor=player1 power=(\w+) rank=3 t=(\d+) until=(\d+) energy=(\d+)", segment)
    assert [(power, int(end) - int(now), int(energy)) for power, now, end, energy in starts] == [
        ("protect", 20000, 70), ("absorb", 20000, 40), ("sight", 20000, 20), ("rage", 5000, 50)]
    assert re.findall(r"FORCE_STOP actor=player1 power=(\w+)", segment) == ["protect", "absorb", "rage"]
    samples = re.findall(r"FORCE_SAMPLE hp=(\d+) energy=(\d+) recover=(\d*)", segment)
    assert len(samples) == 3 and samples[0][:2] == ("100", "20")
    stop = int(re.search(r"FORCE_STOP actor=player1 power=rage t=(\d+)", segment)[1])
    # Cancelling Rage subtracts the unused portion of its duration from recovery.
    assert int(samples[1][0]) < 100 and int(samples[2][2]) == stop + 10000 - (int(starts[-1][2]) - stop)

    drain, _, hunter = drain.partition("BEGIN_HUNTER")
    drain, _, grab = drain.partition("BEGIN_GRAB")
    ticks = re.findall(r"FORCE_DRAIN actor=player1 target=victim grab=0 energy=(\d+) damage=(\d+) hp=(\d+) t=(\d+)", drain)
    print("drain", ticks)
    assert [row[:3] for row in ticks[:3]] == [("4", "0", "64"), ("4", "0", "68"), ("0", "4", "72")]
    assert all(int(b[3]) - int(a[3]) == 208 for a, b in zip(ticks, ticks[1:])), ticks
    energy, until, _ = map(int, re.findall(r"DRAIN_SAMPLE (\d+) (\d+) (\d+)", drain)[0])
    # One activation point plus one per command, even between damage pulses.
    elapsed = until - 500 - int(ticks[0][3])
    assert elapsed > 200 and elapsed % 16 == 0 and energy == 98 - elapsed // 16, (energy, until, ticks)
    assert re.search(r"FORCE_STOP actor=player1 power=drain t=\d+ energy=[1-9]\d*", drain), drain[-900:]
    assert "FORCE_DRAIN actor=" not in drain.partition("FORCE_STOP actor=player1 power=drain")[2]
    decisions = re.findall(r"FORCE_(?:START|DRAIN) actor=hunter .*", hunter)
    print("AI", decisions[:4])
    grabbed = grab.partition("BEGIN_HEAL")[0]
    impacts = [int(t) for t in re.findall(r"FORCE_DRAIN actor=player1 target=victim grab=1 .* t=(\d+)", grabbed)]
    assert len(impacts) >= 2 and all(200 < b - a <= 816 for a, b in zip(impacts, impacts[1:])), impacts
    assert re.search(r"DRAIN_SAMPLE \d+ \d+ 0", grabbed), grabbed[-900:]
    assert "FORCE_STOP actor=player1 power=drain" in grabbed
    assert "FORCE_SAMPLE hp=75 " in grab.partition("BEGIN_HEAL")[2]
    protected = re.findall(r"testMission: name=guard health=(\d+)", drain)
    print("protected", protected)
    # Cmd_Damage_f sends world damage directly to G_Damage. Only the actual
    # Lightning cast invokes WP_AbsorbConversion, once per hit including the tail.
    assert protected == ["495", "485", "465", "465"], protected
    hits = re.findall(r"JEDI_LIGHTNING_HIT t=\d+ caster=player1 target=guard damage=\d+", drain)
    reserves = list(map(int, re.findall(r"GUARD_RESERVE (\d+)", drain)))
    assert len(hits) > 1 and reserves == [30, 30 + len(hits)], (hits, reserves)
    counter = grab.partition("BEGIN_COUNTER")[2]
    assert "FORCE_ESCAPE actor=counter drain=1 grab=0" in counter, counter[-700:]
    assert "FORCE_DRAIN actor=player1 target=counter" not in counter
    assert "FORCE_STOP actor=player1 power=drain" in counter
    assert decisions, "no autonomous Academy cast"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
