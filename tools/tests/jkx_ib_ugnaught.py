# Copyright (C) 2026 JKX
"""Verify that the installed Bespin interaction continues past its absent pose."""

import re


# The worker starts at the same authored position as nav_combustion_console.
# Invoke the installed callback directly so player aim and Force rank cannot
# change what this checks. Observe its clear and rearm without writing either.
CASES = {"bespin_undercity": """
void ibTrick() {
    entity worker = sys.getEntity("q3_combat_actor_spawner_72_actor");
    entity panel = sys.getEntity("q3_trigger_80");
    if (!worker || !panel || panel.getFloatKey("inactive") ||
        worker.getKey("mindtrick_function") != "icarus_mindtrick_72") { return; }
    sys.println("IB_UGNAUGHT ready");
    icarus_mindtrick_72(worker);
    // Both the native program slot and the ICARUS-visible script name
    // follow SET_ANIM_BOTH BOTH_SCARED1, absent from the retail humanoid.
    if (!worker || !panel) { return; }
    if (panel.getFloatKey("inactive") &&
        worker.getKey("mindtrick_function") == "icarus_mindtrick_72" &&
        worker.getKey("scriptName_SET_MINDTRICKSCRIPT") == "bespin_undercity/ugnaught_open_combustion_door") {
        sys.println("IB_UGNAUGHT rearmed");
    }
}
void ibDuringTrick() {
    entity worker = sys.getEntity("q3_combat_actor_spawner_72_actor");
    if (!worker) { return; }
    if (worker.getKey("mindtrick_function") == "" &&
        worker.getKey("scriptName_SET_MINDTRICKSCRIPT") == "") {
        sys.println("IB_UGNAUGHT cleared");
    }
}
"""}


def commands(level, unit):
    yield from ["developer 1", "d_icarus 2", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "com_showFPS 1", "com_showLightCount 1", "g_skill 0", "devmap jk2/" + level, "waitMsec 16000",
                "notarget", "god", "fs_debug 1", f"touchFile maps/jk2/{level}.script", "fs_debug 0",
                f"testMission call ibTrick {unit}", "waitMsec 400", "testMission call ibDuringTrick",
                "waitMsec 6000", "echo IB_DONE", "quit"]


def check(level, log):
    states = re.findall(r"^IB_UGNAUGHT (ready|cleared|rearmed)$", log, re.M)
    if states != ["ready", "cleared", "rearmed"]:
        raise RuntimeError(f"{level} console activation and Mind Trick rearm failed: {states}")
