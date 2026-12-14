"""Check Academy specialist dispatch with a scripted humanoid in the staged Yavin1b."""
import argparse
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "build"))
from convert_yavin import PROFILE, ROOT, RUNTIME, native_run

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
    actor.attack("noghri_stick", "rhand");
    actor.attack("tusken_staff", "rhand");
    actor.setKey("controlledAlt", "0");
    actor.attack("noghri_stick", "rhand");
    actor.attack("tusken_rifle", "rhand");
    sys.println("SPECIALIST_COMPLETE");
}
"""


def run(q4):
    label = "academy-npc-fire"
    unit = PROFILE / "jkx/configs" / "academy_npc_fire.script"
    cfg = unit.with_suffix(".cfg")
    commands = ["developer 1", "g_debugWeapon 1", "com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1",
                "devmap jk3/yavin1b", "waitMsec 10000", "god", "notarget", "echo BEGIN_SPECIALIST",
                "testMission call specialistFire configs/" + unit.name, "waitMsec 6500", "quit"]
    if unit.exists() or cfg.exists():
        raise FileExistsError(unit)
    try:
        unit.write_text(UNIT, encoding="ascii")
        cfg.write_text("\n".join(commands) + "\n", encoding="ascii")
        (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "openQ4-client_x64.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, ["+exec", "configs/" + cfg.name],
                         180, visible=True)
    finally:
        cfg.unlink(missing_ok=True)
        unit.unlink(missing_ok=True)
    segment = log.partition("BEGIN_SPECIALIST")[2]
    shots = re.findall(r"WEAPON_SHOT actor=" + ACTOR + r" weapon=npc_weapon_(\w+) alt=(\d).*?attack=(\w+)", segment)
    print(shots)
    gas = [(int(t), int(d)) for t, d in re.findall(r"NOGHRI_GAS age=(\d+) damage=(\d+)", segment)]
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
