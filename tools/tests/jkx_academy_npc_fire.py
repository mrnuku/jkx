# Copyright (C) 2026 JKX
"""Check Academy specialist dispatch with a scripted humanoid in the staged Yavin1b."""
import argparse
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run
from jkx_actor_session import actor_session

ACTOR = "q3_combat_actor_spawner_616_actor"
UNIT = """
scriptEvent void attack(string attackName, string jointName);
void specialistFire() {
    entity actor = sys.getEntity("q3_combat_actor_spawner_616_actor");
    if ( actor == $null_entity ) { return; }
    actor.setKey("weapon_none", "0");
    actor.setKey("no_ranged_fire", "0");
    actor.setKey("force_fire", "1");
    actor.setKey("controlledAlt", "1");
    actor.attack("jawa", "rhand");
    actor.attack("tusken_rifle", "rhand");
    actor.attack("scepter", "rhand");
    actor.setKey("controlledAlt", "0");
    actor.attack("noghri_stick", "rhand");
    actor.attack("tusken_rifle", "rhand");
    sys.println("SPECIALIST_COMPLETE");
}
void endSpecialistFire() {
    entity actor = sys.getEntity("q3_combat_actor_spawner_616_actor");
    actor.setKey("force_fire", "0");
    actor.setKey("weapon_none", "1");
    actor.setKey("no_ranged_fire", "1");
}
void strikeStaff() {
    $staff_user.setKey("weapon_none", "0");
    $staff_user.setKey("no_ranged_fire", "0");
    $staff_user.setKey("controlledAlt", "1");
    $staff_user.attack("tusken_staff", "rhand");
}
void strikeStick() {
    $staff_user.setKey("controlledAlt", "1");
    $staff_user.attack("noghri_stick", "rhand");
}
void fallSample() {
    sys.println("FALL_SAMPLE pose=" + $player1.getKey("parryFallPose"));
}
void knockDownNPC() {
    float attempt;
    for (attempt = 0; attempt < 8; attempt++) {
        strikeStaff();
        sys.wait(1);
        if ($staff_target.getFloatKey("staffFall") > 0) { return; }
        sys.wait(1);
    }
}
void knockDownPlayer() {
    float attempt;
    for (attempt = 0; attempt < 8; attempt++) {
        strikeStaff();
        sys.wait(1);
        if ($player1.getKey("parryFallPose") != "") {
            fallSample();
            sys.wait(5);
            fallSample();
            sys.wait(2.2);
            fallSample();
            return;
        }
        sys.wait(1);
    }
}
void healthSample() {
    sys.println("STAFFSTATE " + $staff_user.getKey("staff_move") + " " + $staff_user.getOrigin());
    sys.println("POSITIONS " + $player1.getOrigin() + " " + $victim1.getOrigin());
    sys.println("PENETRATION " + $victim1.getHealth() + " " + $victim2.getHealth() + " " + $victim3.getHealth() + " " + $victim4.getHealth());
}
"""


def run(q4):
    label = "academy-npc-fire"
    unit = PROFILE / "jkx/configs" / "academy_npc_fire.script"
    cfg = unit.with_suffix(".cfg")
    commands = ["developer 1", "d_animation 3", "d_weapon 2", "g_skill 1", "g_debugWeapon 1",
                "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "devmap jk3/yavin1b", "waitMsec 10000", "god", "notarget", "echo BEGIN_SPECIALIST",
                "testMission call specialistFire configs/" + unit.name, "waitMsec 4500",
                # The final rifle attack equips Rosh. Forced primary fire would
                # keep generating staff swings in the global frame-command log.
                "testMission call endSpecialistFire",
                'spawn func_static name floor_probe angle 0 origin "294 -4843 900" mins "-1200 -1200 -10" maxs "1200 1700 0" solid 1',
                "setviewpos 294 -4843 978 3 0 0", "waitMsec 500",
                'spawn rosh_penin_noforce name staff_user team 0 npc_class tusken origin "400 -4643 905" angle 0 weapon_none 0 force_fire 0 ignore_enemies 1 passive 1 neverDormant 1',
                'spawn rosh_penin_noforce name staff_target team 1 ignore_enemies 1 health 500 origin "363 -4660 905" angle 180 passive 1 neverDormant 1',
                'spawn rosh_penin_noforce name side_target team 1 ignore_enemies 1 health 500 origin "400 -4686 905" angle 90 passive 1 neverDormant 1',
                "waitMsec 700", "g_showFrameCmds 1", "echo BEGIN_LUNGE", "testMission call strikeStaff", "waitMsec 1650",
                "echo BEGIN_STICK", "testMission call strikeStick", "waitMsec 1600",
                "echo REPEAT_STICK", "testMission call strikeStick", "waitMsec 1600", "echo END_STICK", "g_showFrameCmds 0"]
    # Keep the first three targets in the torso band of the same descending
    # ray. At 360 units the shot strikes a leg and scales the damage to 3/4.
    for i, distance in enumerate((120, 180, 240, 300), 1):
        commands += [f'spawn rosh_penin_noforce name victim{i} team 1 health 1000 ignore_enemies 1 origin "{294 + distance} -4843 905" angle 180 passive 1 neverDormant 1']
    commands += ["give weaponnum 13", "give ammo", "testWeaponScope weapon_concussion_rifle", "waitMsec 1600",
                 "testMission call healthSample", "wait 10", "openq4_testInput 75 zoom", "waitMsec 500",
                 "testMission call healthSample", "waitMsec 4000",
                 # Jedi Master projects to campaign skill 2. Rolls of 15 and
                 # 18 should leave the target standing. Retry ordinary swings.
                 "echo BEGIN_FALL", "g_skill 3", "testMission call knockDownNPC", "waitMsec 19000",
                 "remove staff_target", "remove side_target", "wait 10", "echo BEGIN_PLAYER_FALL",
                 "setviewpos 363 -4660 978 0 0 0", "waitMsec 500", "testMission call knockDownPlayer",
                 "waitMsec 24000", "wait 5", "quit"]
    if unit.exists() or cfg.exists():
        raise FileExistsError(unit)
    try:
        unit.write_text(UNIT, encoding="ascii")
        cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
        (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                         actor_session(cfg), 300, visible=False, render_api="vulkan")
    finally:
        cfg.unlink(missing_ok=True)
        unit.unlink(missing_ok=True)
    segment = log.partition("BEGIN_SPECIALIST")[2]
    shots = re.findall(r"WEAPON_SHOT actor=" + ACTOR + r" weapon=npc_weapon_(\w+) alt=(\d).*?attack=(\w+)", segment)
    # idAnim strips numeric suffixes from framecmd aliases. A torso and
    # legs playing the same swing independently must still sound only once.
    lunge, _, sticks = segment.partition("BEGIN_LUNGE")[2].partition("BEGIN_STICK")
    first, _, repeat = sticks.partition("END_STICK")[0].partition("REPEAT_STICK")
    assert re.findall(r"framecmd: anim=BOTH_TUSKENLUNGE frame=(\d+) cmd=(\w+)", lunge) == [
        ("6", "leftfoot"), ("10", "rightfoot")], lunge
    contacts = re.findall(r"JKX_STEP time=(\d+) clip=BOTH_TUSKENLUNGE1 .*played=1 actor=staff_user", lunge)
    assert len(contacts) == 2 and int(contacts[1]) > int(contacts[0]), contacts
    for sample in (first, repeat):
        swings = re.findall(r"framecmd: anim=BOTH_TUSKENATTACK frame=(\d+) cmd=(\w+)", sample)
        attack = re.search(r"STAFF_TRACE weapon=noghri_stick move=([123]) ", sample)
        assert attack and swings == [("5" if attack[1] == "3" else "7", "sound_upper")], swings
    print(shots)
    print(re.findall(r"STAFF_DAMAGE .*", segment))
    print(re.findall(r"PENETRATION .*", segment))
    if re.findall(r"PENETRATION ([\d ]+)", segment) != ["1000 1000 1000 1000", "775 775 775 1000"]:
        raise AssertionError("Expected three contacts and no fourth hit")
    initial, _, trial = segment.partition("BEGIN_FALL")
    npc, _, player = trial.partition("BEGIN_PLAYER_FALL")
    for target, trace in (("staff_target", npc), ("player1", player)):
        rolls = [int(x) for x in re.findall(r"STAFF_DAMAGE weapon=tusken_staff amount=(\d+)", trace)]
        if (not rolls or any(x not in range(15, 31, 3) for x in rolls)
                or any(x > 19 for x in rolls[:-1]) or rolls[-1] <= 19
                or trace.count(f"STAFF_FALL actor={target} ") != 1):
            raise AssertionError((target, rolls))
    fall = re.search(r"STAFF_FALL actor=staff_target fall=([23]) t=(\d+)", npc)
    rise = re.search(r"STAFF_RISE actor=staff_target fall=([23]) t=(\d+)", npc)
    if not fall or not rise or fall[1] != rise[1] or not 1200 <= int(rise[2]) - int(fall[2]) <= 1750:
        raise AssertionError("Missing or mistimed matching staff recovery")
    # Sample the owned animation, not body_legs (the locomotion request under the override).
    poses = re.findall(r"FALL_SAMPLE pose=(\d*)", player)
    print("Player fall, get-up, release", poses)
    if ("STAFF_FALL actor=player1 " not in player or len(poses) != 3 or
            not poses[0] or not poses[1] or poses[0] == poses[1] or poses[2]):
        raise AssertionError("Player did not hold, get up and release both channels")
    print(re.findall(r"STAFF_(?:DAMAGE|FALL|RISE) .*", trial))
    contacts = re.findall(r"STAFF_DAMAGE weapon=(\w+) amount=(\d+) before=(\d+) after=(\d+)", initial)
    if {weapon for weapon, *_ in contacts} != {"tusken_staff", "noghri_stick"}:
        raise AssertionError(contacts)
    for weapon, amount, before, after in contacts:
        low = 12 if weapon == "noghri_stick" else 10
        if not low <= int(amount) <= 20 or int(before) - int(after) != int(amount):
            raise AssertionError(contacts)
    gas = [(int(t), int(d)) for t, d in re.findall(r"NOGHRI_GAS age=(\d+) damage=(\d+)", segment)]
    for weapon, sound, effect in (
        ("jawa", "bryar_primary", "effects/jk2/bryar_flash.fx"),
        ("tusken_rifle", "sound/jk3/academy_fire_gun.wav", "effects/jk3/tusken_flash"),
        ("noghri_stick", "sound/jk3/academy_noghri_fire.wav", "effects/jk3/noghri_flash"),
    ):
        cue = f"sound={sound} effect={effect}"
        if not any(f"weapon=npc_weapon_{weapon} " in line and cue in line
                   for line in segment.splitlines() if line.startswith("WEAPON_CUE ")):
            raise AssertionError((weapon, cue))
    pulses = [int(t) for t in re.findall(r"NOGHRI_CLOUD age=(\d+)", segment)]
    if not pulses or not gas or pulses[-1] < gas[-1][0] - 250 or any(
            not 250 < end - start <= 362 for start, end in zip([0] + pulses, pulses)):
        raise AssertionError(pulses)
    print("Gas", len(gas), "ticks", gas[:1], gas[-1:])
    if not gas or gas[-1][0] <= 3000 or any(d > 4 or (t > 2500 and d) for t, d in gas):
        raise AssertionError(gas)
    if "SPECIALIST_COMPLETE" not in segment or shots != [
        ("jawa", "0", "jawa_projectile"), ("tusken_rifle", "1", "tusken_projectile"),
        ("scepter", "0", "scepter_hitscan"), ("noghri_stick", "0", "noghri_projectile"),
    ]:
        raise AssertionError(PROFILE / f"jkx/logs/{label}.log")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    run(parser.parse_args().q4)
