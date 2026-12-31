# Copyright (C) 2026 JKX
"""IB11 installed campaign cast and cinematic camera probes."""

import re


RECEIVER = "scriptEvent entity jkxAffectReceiver(string target);\n"

# Follow the dark-side ending's spawn order. Runner 297 sets the cull radius
# immediately, then starts BOTH_CIN_1 on the rocks after 7500 ms.
ROCKS = RECEIVER + """
void ibProbe() {
    entity source = sys.getEntity("q3_cinematic_actor_spawner_222");
    if (!source || source.getKey("spawn_actor_alias") != "rocks") { return; }
    $player1.useNamedTarget("rocks_clip", "spawn_291_run_1:318");
    $player1.useNamedTarget("end_jaden1_DS", "spawn_291_run_1:346");
    $player1.useNamedTarget("end_jaden2_DS", "spawn_291_run_1:377");
    $player1.useNamedTarget("end_jaden3_DS", "spawn_291_run_1:408");
    $player1.useNamedTarget("end_kyle1_DS", "spawn_291_run_1:439");
    $player1.useNamedTarget("end_kyle3_DS", "spawn_291_run_1:469");
    $player1.useNamedTarget("end_luke1_DS", "spawn_291_run_1:499");
    sys.wait(0.2);
    $player1.useNamedTarget("rocks", "spawn_291_run_1:577");
    sys.wait(0.25);
    entity piece = $player1.jkxAffectReceiver("rocks");
    if (!piece || piece.getKey("npc_type") != "rocks" ||
        piece.getKey("source_script_targetname") != "rocks") { return; }
    $player1.useNamedTarget("end_cine_DS", "spawn_291_run_1:621");
    sys.wait(0.5);
    if (piece.getFloatKey("render_cull_radius") != 1000 || piece.getFloatKey("anim_hold_until") == -1) { return; }
    float previous = piece.getFloatKey("anim_task_serial");
    sys.println("IB_ROCKS_BOUND " + piece.getName());
    sys.wait(7.7);
    if (!piece) { return; }
    if (piece == $player1.jkxAffectReceiver("rocks") &&
        piece.getFloatKey("anim_hold_until") == -1 && piece.getFloatKey("anim_task_serial") > previous) {
        sys.println("IB_ROCKS_HELD " + piece.getName());
    }
}
"""

# Runner 462 activates cinematic 36. Runner 511 disarms the prisoner and
# holds BOTH_CROUCH3 before the later surrender sequence.
PRISONER = RECEIVER + """
void ibProbe() {
    entity guard = sys.getEntity("q3_combat_actor_spawner_1125_actor");
    if (!guard || $player1.jkxAffectReceiver("prisonertrooper2") != guard) { return; }
    $player1.useNamedTarget("cinematic36_script", "runner_462:3979");
    sys.wait(0.35);
    if (!guard) { return; }
    if (guard.getFloatKey("anim_hold_until") == -1 && guard.getFloatKey("anim_hold_legs_until") == -1) {
        sys.println("IB_PRISONER " + guard.getName());
    }
}
"""

def camera_probe(tag, opening=False):
    event = 'jkxCameraBegin(ibTag, 90)' if opening else 'jkxCameraCut(ibTag)'
    return f"""
void ibMarker() {{
    string ibTag = "{tag}";
    entity marker = sys.jkxFindTag(ibTag);
    if (!marker) {{ return; }}
    vector initial = marker.getOrigin();
    if (!sys.{event}) {{ return; }}
    entity cam = sys.getEntity("q3_ref_tag_");
    if (!cam || cam == marker || sys.vecLength(initial - cam.getOrigin()) > 0.1) {{ return; }}
    vector facing = sys.angToForward(cam.getAngles()) - sys.angToForward(marker.getAngles());
    if (sys.vecLength(facing) > 0.01 || !sys.jkxCameraVector(0, initial + '0 0 16', 0)) {{ return; }}
    if (sys.vecLength(initial - marker.getOrigin()) < 0.1 && sys.jkxFindTag(ibTag) == marker) {{
        sys.println("IB_MARKER " + ibTag);
    }}
}}
"""


MARKERS = {"doom_comm": "cinematic27_start_cam", "ns_streets": "slide1_cam", "kor2": "closingCreditsCam"}
CASES = {level: camera_probe(tag, level == "kor2") for level, tag in MARKERS.items()}
CASES["kor2"] += ROCKS
CASES["yavin_final"] = PRISONER
CASES["t2_trip"] = RECEIVER + """
void ibSwoop() {
    entity intro = $player1.jkxAffectReceiver("introswoop");
    entity outro = $player1.jkxAffectReceiver("endswoop");
    if (intro) {
        if (intro.getFloatKey("anim_hold_legs_until") == -1) { sys.println("IB_INTRO " + intro.getName()); }
    }
    if (outro) {
        if (outro.getFloatKey("anim_hold_legs_until") == -1) { sys.println("IB_OUTRO " + outro.getName()); }
    }
}
"""


def commands(level, unit):
    if level == "t2_trip":
        yield from ["developer 1", "d_icarus 2", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                    "com_showFPS 1", "com_showLightCount 1", "devmap jk3/t2_trip", "waitMsec 2000",
                    "fs_debug 1", "touchFile maps/jk3/t2_trip.script", "fs_debug 0",
                    f"testMission call ibSwoop {unit}", "testMission q3_vehicle_613", "waitMsec 15000",
                    "trigger q3_runner_84", "waitMsec 1300", "testMission call ibSwoop",
                    "testMission q3_vehicle_87", "wait 10", "echo IB_DONE", "quit"]
        return
    title = "jk3" if level == "kor2" else "jk2"
    if level == "doom_comm":
        # Preserve the voice waits that pace the opening walk. Auto-skip
        # runs later dialogue poses before the actor can reach the marker.
        yield from ["g_autoSkipCinematics 0", "ai_debugActions *"]
    yield from ["developer 1", "d_icarus 2", "com_skipLoadingContinue 1", "com_loadingContinueAutoAdvance 1",
                "com_showFPS 1", "com_showLightCount 1", "g_skill 0", f"devmap {title}/{level}",
                "waitMsec 22000" if level == "doom_comm" else "waitMsec 16000",
                "notarget", "god", "fs_debug 1", f"touchFile maps/{title}/{level}.script", "fs_debug 0"]
    if level == "doom_comm":
        yield 'ai_debugActions ""'
    if level == "kor2":
        yield from [f"testMission call ibProbe {unit}", "waitMsec 12000"]
    if level in MARKERS:
        yield from ["g_autoSkipCinematics 0", "testMission call ibMarker" + ("" if level == "kor2" else f" {unit}")]
    else:
        yield from [f"testMission call ibProbe {unit}", "waitMsec 750", "testMission q3_combat_actor_spawner_1125_actor"]
    yield from ["wait 10", "echo IB_DONE", "quit"]


def check(level, log):
    if level == "t2_trip":
        for marker, actor, clip in (("INTRO", 613, 1), ("OUTRO", 87, 8)):
            if not re.search(rf"^IB_{marker} q3_vehicle_{actor}$", log, re.M) or not re.search(
                    rf"^testMissionAnim: name=q3_vehicle_{actor} .*allClip=BOTH_CIN_{clip}\b", log, re.M):
                raise RuntimeError(f"Swoop {actor} did not hold BOTH_CIN_{clip}")
        return
    if level == "doom_comm":
        # Runner 2163 holds BOTH_WALK1TALKCOMM1 again 500 ms into KYLE_WALK1.
        # Only physical contact with the goal produces NPC_NAV_REACHED.
        goal = "cinematic27_kyle_stop"
        start = re.search(rf"^NPC_NAV_START t=\d+ actor=(jkxNPC_cinematic2_kyle_with_props_\d+) goal={goal} ", log, re.M)
        if not start or not re.search(rf"^NPC_NAV_REACHED actor={start[1]} goal={goal}\b", log[start.end():], re.M):
            raise RuntimeError("Doom Comm cinematic Kyle did not reach his walk goal through the animation hold")
        if re.search(rf"JKX_NAVGOAL_UNREACHED {start[1]}: '{goal}'", log):
            raise RuntimeError("Doom Comm reported an interrupted walk despite cinematic Kyle's arrival")
    if level in MARKERS:
        if f"IB_MARKER {MARKERS[level]}" not in log:
            raise RuntimeError(f"Camera did not resolve the plain reference tag on {level}")
        if level != "kor2":
            return
    if level == "kor2":
        if not re.search(r"^IB_ROCKS_BOUND (\S+)$.*?^IB_ROCKS_HELD \1$", log, re.M | re.S):
            raise RuntimeError("Korriban rocks did not receive the cull radius and delayed animation hold")
        return
    actor = "q3_combat_actor_spawner_1125_actor"
    if not re.search(rf"^IB_PRISONER {actor}$", log, re.M) or not re.search(
            rf"^testMissionAnim: name={actor} .*torsoClip=BOTH_CROUCH3\b", log, re.M):
        raise RuntimeError("Yavin prisoner did not enter the scripted held crouch")
