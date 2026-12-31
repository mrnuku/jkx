# Copyright (C) 2026 JKX
"""Installed campaign cast ownership, startup and cinematic-to-combat handoff."""

import re

from jkx_ib_cast import camera_probe


# The player start targets cinematic10script. Observe Morgan's initial AFFECT
# without activating the runner or spawning either actor from the fixture.
VALLEY = """scriptEvent entity jkxAffectReceiver(string target);
void ibMorgan() {
    entity scene = sys.getEntity("q3_runner_34");
    entity father = sys.getEntity("q3_combat_actor_spawner_124_actor");
    if (!scene || !father) { return; }
    sys.println("IB_VALLEY " + scene.getKey("count") + " " + father.getKey("npc_type") +
                " " + father.getKey("camera_group") + " hidden=" + father.isHidden());
    if (scene.getKey("count") != "0" || scene.jkxAffectReceiver("cinematic10_morgan") != father ||
        father.getKey("source_targetname") != "cinematic10_morgan" ||
        father.getKey("npc_type") != "morgankatarn" || father.getFloatKey("team") != 2 ||
        !father.getFloatKey("cinematic") || father.getKey("camera_group") != "cinematic10_morgan" ||
        father.getFloatKey("script_walk_speed") != 55) { return; }
    if (father.isHidden()) { sys.println("IB_MORGAN hidden"); }
    else { sys.println("IB_MORGAN visible"); }
}
"""

CASES = {"valley": VALLEY + camera_probe("intofire_cam1")}


def commands(level, unit):
    yield from ["developer 1", "d_icarus 2", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "com_showFPS 1", "com_showLightCount 1", "g_skill 0", "g_autoSkipCinematics 0",
                "devmap jk2/" + level, "waitMsec 1600", "fs_debug 1", f"touchFile maps/jk2/{level}.script",
                "fs_debug 0", f"testMission call ibMorgan {unit}", "waitMsec 3000", "testMission call ibMorgan",
                "waitMsec 6500", "testMission call ibMorgan", "waitMsec 4500", "testMission call ibMorgan",
                "wait 6", "testMission call ibMarker", "wait 10", "echo IB_DONE", "quit"]


def check(level, log):
    rows = re.findall(r"^IB_MORGAN (hidden|visible)$", log, re.M)
    if not rows or rows[0] != "hidden" or "visible" not in rows:
        raise RuntimeError(f"{level} cinematic10 did not hide and reveal Morgan: {rows}")
    if "IB_MARKER intofire_cam1" not in log:
        raise RuntimeError("Valley camera did not resolve the plain reference tag")


# Runner 60 creates the doubles. Exercise the original Galak AFFECT callback
# and the two USEs at the end of cinematic32 without running a second camera.
GALAK = """scriptEvent entity jkxAffectReceiver(string target);
void ibGalak() {
    entity scene = sys.getEntity("q3_runner_1699");
    entity actors = sys.getEntity("q3_runner_60");
    entity intro = sys.getEntity("q3_combat_actor_spawner_1697");
    entity battle = sys.getEntity("q3_combat_actor_spawner_75");
    if (!scene || !actors || !intro || !battle || intro.getFloatKey("source_spawnflags") != 97 ||
        battle.getFloatKey("source_spawnflags") != 1 || intro.getKey("def_spawn_actor") != "galak_mech" ||
        battle.getKey("def_spawn_actor") != "galak_mech" ||
        !!sys.getEntity("q3_combat_actor_spawner_1697_actor") || !!sys.getEntity("q3_combat_actor_spawner_75_actor")) {
        return;
    }
    actors.activate($player1);
    sys.wait(1);
    entity pilot = scene.jkxAffectReceiver("cinematic32_galak");
    if (!pilot || pilot != sys.getEntity("q3_combat_actor_spawner_1697_actor") ||
        pilot.getKey("npc_type") != "galak_mech" || !pilot.getFloatKey("cinematic") ||
        pilot.getKey("shieldRaised") != "") { return; }
    scene.jkxAffect("cinematic32_galak", "icarus_runner_1699_affect_442", "runner_1699:442");
    sys.wait(0.4);
    if (!pilot || pilot.getKey("camera_group") != "cinematic32_galak") { return; }
    sys.println("IB_GALAK cinematic");
    scene.useNamedTarget("remove_guys", "runner_1699:15794");
    scene.useNamedTarget("spawngalak", "runner_1699:15823");
    sys.wait(1.5);
    entity boss = scene.jkxAffectReceiver("galak_mech");
    if (!boss || boss != sys.getEntity("q3_combat_actor_spawner_75_actor") ||
        !!sys.getEntity("q3_combat_actor_spawner_1697_actor") || boss.getFloatKey("cinematic") ||
        boss.getKey("source_targetname") != "galak_mech" || boss.getKey("source_death_target") != "damage_level" ||
        boss.getFloatKey("shieldRaised") <= 0 || boss.getKey("fx_beam") != "effects/jk2/galak/trace_beam") { return; }
    sys.println("IB_GALAK combat");
}
"""


def galak_commands():
    yield from ["wait 6", "testMission call ibGalak", "waitMsec 4000"]


def check_galak(log):
    rows = re.findall(r"^IB_GALAK (cinematic|combat)$", log, re.M)
    if rows != ["cinematic", "combat"]:
        raise RuntimeError(f"Galak cinematic double to shielded mech handoff failed: {rows}")
