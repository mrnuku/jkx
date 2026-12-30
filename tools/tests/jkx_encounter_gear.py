# Copyright (C) 2026 JKX
"""Exercise the resolved SP reinforcement loadout, damage path and native drops."""
from pathlib import Path
import re
import sys

from jkx_spawn_admission import PROFILE, ROOT, RUNTIME, native_run

OBSERVER = """
void inspectExtras() {
    float i;
    for (i = 0; i < 128; i++) {
        entity e = sys.getEntity("*" + i);
        if (e != $null_entity) {
            if (e.getIntKey("reinforcement_extra")) {
                sys.println("EXTRA " + e.getName() + " shield=" + e.getKey("npc_shield") + " weapon=" + e.getKey("weapon_attack"));
            }
        }
    }
}
"""


def run(q4):
    label = "encounter_gear"
    cfg = PROFILE / "jkx/configs" / (label + ".cfg")
    script = cfg.with_suffix(".script")
    cfg.parent.mkdir(parents=True, exist_ok=True)
    commands = ["developer 1", "d_ai 2", "d_weapon 2", "com_skipLoadingContinue 1",
                "com_loadingContinueAutoAdvance 1", "com_showFPS 1", "com_showLightCount 1",
                "devmap jk2/pit", "waitMsec 1000", "god", "notarget", "remove tavion",
                "setviewpos 128 -1080 264 0", "wait 8", "jkx_enemyDensity 2", "jkx_enemyEquipment 2",
                "jkx_enemyVariety 0", "testMission call inspectExtras configs/" + script.name, "wait 4"]
    cases = [("jk2", "stormtrooper", 10, "repeater"), ("jk3", "academy_snowtrooper", 223, "flechette")]
    for title, model, seed, weapon in cases:
        prefix = "jkxStormtrooper_" + model + "_"
        commands += [f"echo BEGIN_{title}", f"jkx_encounterSeed {seed}",
                     f'spawn combat_actor_spawner name wave_{title} title {title} def_spawn_actor {model} '
                     'q3_source_entity 9901 origin "232 -1080 216" source_origin "232 -1080 216" '
                     'actor_z_offset "-24" angle 180 reinforcement_count 1 '
                     'reinforcement_1_origin "312 -1080 192" reinforcement_1_density 2',
                     "wait 4", f"trigger wave_{title}", "wait 8", f"remove wave_{title}_actor", "wait 4",
                     "testMission call inspectExtras", "wait 4", f"physicsDamage {prefix} damage_e11_player 0.5",
                     "wait 6", "testMission call inspectExtras", "wait 4", "notarget", "waitMsec 5000", "notarget",
                     f"physicsDamage {prefix} damage_force_lightning 100", "waitMsec 800", f"echo END_{title}"]
    # High variety selects an officer on the first roll. The second slot
    # must stay a grunt even if its own roll would allow another specialist.
    commands += ["jkx_enemyDensity 3", "jkx_enemyVariety 2", "jkx_enemyEquipment 0", "jkx_encounterSeed 342",
                 'spawn combat_actor_spawner name mix title jk2 def_spawn_actor stormtrooper '
                 'q3_source_entity 9901 origin "208 -1080 216" source_origin "208 -1080 216" '
                 'actor_z_offset "-24" angle 180 reinforcement_count 2 '
                 'reinforcement_1_origin "208 -1144 192" reinforcement_1_density 2 '
                 'reinforcement_2_origin "208 -1024 192" reinforcement_2_density 3',
                 "wait 4", "trigger mix", "wait 10", "jkx_enemyDensity 1", "jkx_enemyVariety 0",
                 "jkx_encounterSeed 0", "d_ai 0", "d_weapon 0", "quit"]
    created = []
    try:
        for path, body in ((cfg, "\n".join(commands) + "\n"), (script, OBSERVER)):
            with path.open("x", encoding="ascii") as output:
                created.append(path)
                output.write(body)
        (PROFILE / (label + "-process.log")).unlink(missing_ok=True)
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label,
                         ["+set", "r_mode", "-1", "+set", "r_windowWidth", "1280", "+set", "r_windowHeight", "720",
                          "+set", "r_screen", "1", "+exec", "configs/" + cfg.name], 240, render_api="vulkan")
    finally:
        for path in created:
            path.unlink()
    for title, model, seed, weapon in cases:
        section = log.partition("BEGIN_" + title)[2].partition("END_" + title)[0]
        actor = rf"jkxStormtrooper_{model}_\d+"
        shields = re.findall(rf"EXTRA {actor} shield=(\d+) weapon={weapon}", section)
        shots = re.findall(rf"WEAPON_SHOT actor={actor} weapon=weapon_{weapon} alt=0", section)
        drops = re.findall(rf"JKX_SP_DROP actor={actor} item=(\S+)", section)
        print(title, shields, len(shots), drops)
        if len(shields) != 2 or not (int(shields[1]) < int(shields[0]) == 50) or not shots or not any(weapon in d for d in drops):
            raise RuntimeError(f"Check {title} in {label}.log")
    mixed = re.findall(r"JKX reinforcement source=mix .*? profile=(\S+)", log)
    print("mixed", mixed)
    if len(mixed) != 2 or mixed[0] != "outcast_stofficer" or mixed[1] not in ("stormtrooper", "outcast_stormtrooper2"):
        raise RuntimeError(f"Check mixed squad in {label}.log")


if __name__ == "__main__":
    run(Path(sys.argv[1]))
