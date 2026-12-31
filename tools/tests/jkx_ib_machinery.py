# Copyright (C) 2026 JKX
"""Outcast installed-map probes for world fields and sentry trigger chains."""

import re

import jkx_ib_outcast_cast as cast


# G_SpawnEntitiesFromString calls SP_worldspawn directly, bypassing F_PARM1.
# Query ENTITYNUM_WORLD by number because Q4 may supply its name from a def.
REACTOR = """
void ibBeam(string propName, string tagName) {
    entity emitter = sys.getEntity(propName);
    entity goalTag = sys.getEntity(tagName);
    if (!emitter || !goalTag || !emitter.getFloatKey("scripted_mover")) { return; }
    vector delta = emitter.getOrigin() - goalTag.getOrigin();
    vector facing = sys.angToForward(emitter.getAngles()) - sys.angToForward(goalTag.getAngles());
    if (sys.vecLength(delta) < 0.1 && sys.vecLength(facing) < 0.01) {
        sys.println("IB_BEAM " + propName + " " + tagName);
    }
}
void ibProbe() {
    entity ibWorld = sys.getEntity("*4094");
    entity sniper = sys.getEntity("q3_combat_actor_spawner_147");
    if (!ibWorld || !sniper || ibWorld.getKey("classname") != "worldspawn" ||
        ibWorld.getKey("title") != "jk2" || sniper.getKey("spawn_actor_alias") != "st_sniper4") { return; }
    sys.println("IB_PARMS world=[" + ibWorld.getKey("source_parm1") + "] sniper=[" +
                sniper.getKey("source_parm1") + "]");
""" + "".join(
    f'    ibBeam("q3_prop_{1177 + i}", "q3_ref_tag_{side}_beam_pos{i % 3 + 1}");\n'
    for i, side in enumerate(["floor"] * 3 + ["ceiling"] * 3)
) + "}\n"

# Runner 109 uses d_spawn to arm two trigger_once brushes via target_activate.
# t333/t337 identify the spawners only. common/oz_attack sets Kyle as enemy.
GROUPS = {"t333": (1180, 1181), "t337": (1183, 1184, 1185, 1188)}
SHIELDS = """
void ibArm() {
    entity generator = sys.getEntity("q3_prop_45");
    if (!generator) { return; }
    if (generator.getFloatKey("anim_end") == 1 && generator.getFloatKey("script_shader_anim")) {
        sys.println("IB_GENERATOR");
    }
    entity firstGate = sys.getEntity("q3_trigger_97");
    entity secondGate = sys.getEntity("q3_trigger_1186");
    if (!firstGate || !secondGate || !firstGate.getFloatKey("inactive") ||
        !secondGate.getFloatKey("inactive")) { return; }
    $player1.useNamedTarget("d_spawn", "runner_109:938");
    sys.wait(0.3);
    if (firstGate.getFloatKey("inactive") || secondGate.getFloatKey("inactive")) { return; }
    firstGate.activate($player1);
    secondGate.activate($player1);
    sys.wait(0.3);
    if (firstGate.getFloatKey("trigger_retired") && secondGate.getFloatKey("trigger_retired")) {
        sys.println("IB_SENTRY_GATES");
    }
}
void ibSentry(string number) {
    entity drone = sys.getEntity("q3_combat_actor_spawner_" + number + "_actor");
    if (!drone || drone.getKey("source_targetname") != "" ||
        drone.getKey("source_script_targetname") != "") { return; }
    sys.println("IB_SENTRY " + number + " enemy=" + drone.getKey("script_enemy") +
                " shots=" + drone.getFloatKey("sentry_shots"));
}
void ibSample() {
""" + "".join(f'    ibSentry("{n}");\n' for group in GROUPS.values() for n in group) + "}\n"
CASES = {"cairn_reactor": REACTOR, "doom_shields": SHIELDS + cast.GALAK}


def commands(level, unit):
    yield from ["developer 1", "d_icarus 2", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "com_showFPS 1", "com_showLightCount 1", "g_skill 0", "devmap jk2/" + level, "waitMsec 16000",
                "god", "fs_debug 1", f"touchFile maps/jk2/{level}.script", "fs_debug 0"]
    if level == "doom_shields":
        # Leave targeting enabled. Present Kyle in each group's sightline.
        yield from [f"testMission call ibArm {unit}", "waitMsec 1800", "testMission call ibSample", "wait 6",
                    "setviewpos 1856 2336 16 270", "waitMsec 3000", "testMission call ibSample", "wait 6",
                    "setviewpos 1328 1920 56 0", "waitMsec 3000", "testMission call ibSample"]
        yield from cast.galak_commands()
    else:
        yield f"testMission call ibProbe {unit}"
    yield from ["wait 10", "echo IB_DONE", "quit"]


def check(level, log):
    if level == "cairn_reactor":
        if "IB_PARMS world=[] sniper=[5]" not in log:
            raise RuntimeError("Cairn world and ordinary spawn parm handling diverged")
        if len(set(re.findall(r"^IB_BEAM (q3_prop_\d+)", log, re.M))) != 6:
            raise RuntimeError("Cairn emitters did not all reach the authored tags and facing")
        return
    if "IB_GENERATOR" not in log:
        raise RuntimeError("Doom Shields generator did not retain the end frame and shader flag")
    if not re.search(r"^IB_SENTRY_GATES$", log, re.M):
        raise RuntimeError("d_spawn did not arm and retire both sentry triggers")
    enemies = set()
    for alias, group in GROUPS.items():
        shots = 0
        for number in group:
            rows = re.findall(rf"^IB_SENTRY {number} enemy=(-?\d+) shots=(\d+)(?:\.0+)?$", log, re.M)
            if not rows or int(rows[0][0]) == 0:
                raise RuntimeError(f"Sentry {number} missing, retained a spawner alias or failed oz_attack")
            enemies.update(enemy for enemy, _ in rows)
            shots += max(int(count) for _, count in rows)
        if not shots:
            raise RuntimeError(f"No sentry in {alias} launched a bolt")
    if len(enemies) != 1:
        raise RuntimeError(f"Sentry groups received different script enemies: {enemies}")
    cast.check_galak(log)
