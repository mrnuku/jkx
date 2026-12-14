"""Autonomous Academy specialist attacks against a stationary actor in Yavin1b."""
import argparse
import re
from pathlib import Path

from jkx_academy_force import PROFILE, ROOT, RUNTIME, native_run


GROUPS = {
    "staff": (("tusken", 47), ("noghri", 43), ("tuskensniper", 320)),
    "ranged": (("saboteursniper", 420), ("gran2", 53), ("gran", 380)),
}


def run(q4, skill, group):
    label = f"academy-infantry-{group}-{skill}"
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    commands = ["developer 1", f"g_skill {skill}", "ai_debugActions *", "g_debugWeapon 1",
                "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "devmap jk3/yavin1b", "waitMsec 10000", "god", "notarget",
                'spawn func_static name floor_probe angle 0 origin "294 -4843 900" mins "-1200 -1200 -10" maxs "1200 1700 0" solid 1',
                "setviewpos 294 -4843 978 3 0 0"]
    for role, gap in GROUPS[group]:
        commands += [f"echo BEGIN_{role}",
                     'spawn rosh_penin_noforce name victim team 0 ignore_enemies 1 health 500 origin "600 -4643 905" angle 180 passive 1 neverDormant 1',
                     "waitMsec 500", "testMission victim",
                     f'spawn academy_{role} name hunter team 1 origin "{600-gap} -4643 905" angle 0 neverDormant 1',
                     "waitMsec 5000", "testMission hunter", "testMission victim", "remove hunter", "remove victim", "wait 10"]
    commands += ["quit"]
    with cfg.open("x", encoding="ascii") as output:
        output.write("\n".join(commands) + "\n")
    try:
        (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "openQ4-client_x64.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, ["+exec", "configs/" + cfg.name],
                         180, visible=True)
    finally:
        cfg.unlink(missing_ok=True)
    assert "unknown NPC voice profile 'tusken'" not in log
    assert "unknown NPC voice profile 'noghri1'" not in log
    for role, gap in GROUPS[group]:
        section = re.split(rf"BEGIN_{role}\s+", log)[1].split("BEGIN_")[0]
        before, after = map(int, re.findall(r"testMission: name=victim health=(-?\d+)", section))
        print(role, "victim health", before, "to", after)
        assert after < before
        if group == "ranged":
            attack = {"saboteursniper": "disruptor", "gran": "thermal", "gran2": "melee"}[role]
            assert f"hunter: attack {attack} " in section, role
        elif role == "tuskensniper":
            assert "WEAPON_SHOT actor=hunter weapon=npc_weapon_tusken_rifle alt=1" in section
        else:
            weapon = "tusken_staff" if role == "tusken" else "noghri_stick"
            assert f"STAFF_DAMAGE weapon={weapon} " in section


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--skill", type=int, default=1, choices=range(3))
    parser.add_argument("--group", choices=GROUPS, default="staff")
    args = parser.parse_args()
    run(args.q4, args.skill, args.group)
