# Copyright (C) 2026 JKX
"""Exercise armor, regional damage and Academy arm injuries on the four staged variants."""
import argparse
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run


def run(q4, title):
    academy = title == "jk3"
    label = "campaign_damage_" + title
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    commands = ["com_showFPS 1", "com_showLightCount 1", "developer 1", "d_physics 3", "com_skipLoadingContinue 1",
                "set handicap 100", "g_useDynamicProtection 0", "g_debugDamage 1",
                "devmap jk3/yavin1b" if academy else "devmap jk2/pit",
                "waitMsec 9500" if academy else "waitMsec 1500", "notarget"]
    cases = {"low": (10, "10", 94, 6), "full": (80, "10", 100, 70),
             "chip": (10, "1", 99, 9), "head": (10, "10 damage_force_lightning cranium", 88, 6)}
    for name, (armor, attack, _, _) in cases.items():
        attack = attack if " " in attack else attack + " damage_force_lightning"
        commands.extend(["give health 100", f"give armor {armor}", f"echo HIT_{name}",
                         f"damage player1 {attack}", "testMission player1", f"echo END_{name}"])
    if academy:
        commands.append("broadsword 2")
    commands.extend(["give health 100", "give armor 0", "echo DEATH_BEGIN",
                     "damage player1 200 damage_force_lightning cranium", "wait 15", "echo DEATH_END"])
    cfg.parent.mkdir(parents=True, exist_ok=True)
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands + ["quit"]) + "\n")
    try:
        (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True), PROFILE,
                         ROOT / ".tmp/jkx/runtime-cache", label,
                         ["+set", "win_xpos", "7680", "+set", "win_ypos", "80",
                          "+exec", "configs/" + cfg.name], 240, visible=True)
    finally:
        cfg.unlink()
    fatal = log.partition("DEATH_BEGIN")[2].partition("DEATH_END")[0]
    deaths = re.findall(r"JKX_DEATH_REACTION actor=player1 .*?pose=(\d+) clip=(\w+)", fatal)
    if deaths != [("17", "BOTH_DEATH17")]:
        raise AssertionError((label, deaths, fatal[-900:]))
    print(title, "lightning death", deaths[0])
    handoff = re.findall(r"JKX_RAGDOLL_FINAL_FRAME name=player1 clip=(\w+) frame=(\d+) joints=(\d+) "
                         r"position_error=([\d.]+) axis_error=([\d.]+)", fatal)
    if academy:
        if (len(handoff) != 1 or handoff[0][:3] != ("BOTH_DEATH17", "0", "54")
                or float(handoff[0][3]) > 0.01 or float(handoff[0][4]) > 0.001):
            raise AssertionError((label, handoff, fatal[-1400:]))
        print(title, "authored death AF", handoff[0])
    elif handoff:
        raise AssertionError((label, handoff))
    for name, (_, _, hp, shield) in cases.items():
        section = log.partition("HIT_" + name)[2].partition("END_" + name)[0]
        health = re.search(r"testMission: name=player1 health=(\d+)", section)
        armor = re.search(r"testMissionPlayer: name=player1 armor=(\d+)", section)
        if not health or not armor or (int(health[1]), int(armor[1])) != (hp, shield):
            raise AssertionError((label, name, section[-800:]))
        print(title, name, hp, shield)


def multiplayer(q4, academy):
    """Use a listen server so console damage can name a posed joint."""
    label = "arena_arm_injury" if academy else "arena_mp_armor"
    arena = "jk3/pit_mp_contact" if academy else "jk2/pit_mp"
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    commands = ["com_showFPS 1", "com_showLightCount 1", "developer 1", "com_skipLoadingContinue 1",
                "g_debugDamage 1", "d_predictionLog 1", "g_spawnInvulnerability 0", f"g_armBreakage {int(academy)}",
                f"spawnServer {arena}", "waitMsec 12000", "echo START_HITS"]
    if academy:
        commands += ["damage player1 104 damage_force_lightning rhumerus", "wait 10", "echo LAST_POINT",
                     "damage player1 1 damage_force_lightning rhand", "wait 10",
                     "damage player1 1 damage_force_lightning rhumerus"]
    else:
        commands += ["give armor", "damage player1 10 damage_force_lightning",
                     "damage player1 1 damage_stun_baton"]
    commands += ["wait 40", "echo END_HITS", "quit"]
    cfg.parent.mkdir(parents=True, exist_ok=True)
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands) + "\n")
    try:
        (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True), PROFILE,
                         ROOT / ".tmp/jkx/runtime-cache", label,
                         ["+set", "win_xpos", "7680", "+set", "win_ypos", "80",
                          "+set", "si_pure", "0", "+set", "si_map", arena,
                          "+exec", "configs/" + cfg.name], 120, visible=True, arena_mode="DM")
    finally:
        cfg.unlink()
    section = log.partition("START_HITS")[2].partition("END_HITS")[0]
    if not academy:
        splits = re.findall(r"client:0 health:100 damage:(\d+) armor:(\d+) attacker:world", section)
        if splits != [("0", "10"), ("11", "11")]:
            raise AssertionError((label, splits))
        print("JK2MP full absorption followed by half absorption", splits)
        return
    before, _, after = section.partition("LAST_POINT")
    hits = re.findall(r"JKX_HIT_REGION slot=0 region=(\d+) posed=(\d+)", section)
    if ("damage:79 armor:25" not in before or "JKX_ARM " in before or
            hits != [("12", "12"), ("14", "14"), ("12", "12")] or
            len(re.findall(r"JKX_ARM slot=0 life=\d+ side=4 ", after)) != 1):
        raise AssertionError([line for line in section.splitlines() if
                              any(x in line for x in ("JKX_ARM", "JKX_HIT_REGION", "client:0", "no joint"))])
    print("JK3MP right arm injury exactly once at 79 arm + 1 hand")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--arm-only", action="store_true")
    args = parser.parse_args()
    if not args.arm_only:
        for game in ("jk2", "jk3"):
            run(args.q4, game)
        multiplayer(args.q4, False)
    multiplayer(args.q4, True)
