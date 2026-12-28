# Copyright (C) 2026 JKX
"""Staged, muted single-process JKX title test. Uses only the dedicated automation profile."""
import argparse
import math
from pathlib import Path
import re
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from convert_yavin import PROFILE, RUNTIME, native_run

TAG_FIXTURE = [
    'spawn info_map_marker name title_tag_marker navgoal_half_width 16 navgoal_name title_heading '
    'source_angles "9 67 5" origin "304 -4848 510" hide 1 solid 0',
    'spawn func_cameraview name q3_ref_tag_fixture ref_tag 1 ignore_enemies 1 origin "296 -4848 510"',
    "wait 4", "testMission call playerChannels::checkTags", "wait 2",
]

PLAYER_CHANNELS = """#ifndef JKX_NATIVE_FIND_TAG
#define JKX_NATIVE_FIND_TAG
scriptEvent entity jkxFindTag( string tag );
#endif
scriptEvent float playBodyAnim( string clip );
scriptEvent float jkxSetActor( string field, float value );
scriptEvent float jkxHoldAnim();
scriptEvent float jkxHoldUpperAnim();
scriptEvent float jkxPlayUpperAnim( string clip );
scriptEvent float jkxPlayLowerAnim( string clip );
scriptEvent float jkxMatchAnimBoth( string clip );
namespace playerChannels {
void checkTags() {
    entity goal = sys.jkxFindTag( "TITLE_HEADING" );
    if ( !goal ) { return; }
    if ( goal.getName() != "title_tag_marker" ) { return; }
    if ( sys.vecLength( goal.getOrigin() - '304 -4848 510.125' ) > 0.001 ) { return; }
    if ( sys.vecLength( goal.getAngles() - '9 67 5' ) > 0.01 ) { return; }
    entity camera = sys.jkxFindTag( "fixture" );
    if ( !camera ) { return; }
    if ( camera.getName() != "q3_ref_tag_fixture" ) { return; }
    // Actors are valid dynamic navigation targets, but are never TAG_Add entries.
    entity alias = sys.jkxFindTag( "visitor" );
    if ( alias ) { return; }
    sys.println( "TITLE_TAG_LOOKUP_OK" );
}
void prepareDeparture() {
    $player1.setKey( "force_pull_level", "1" );
    $player1.setKey( "seeker_count", "3" );
    $player1.setKey( "sentry_count", "2" );
}
void beginSplit() {
    entity player = sys.getEntity( "player1" );
    if ( !player.playBodyAnim( "BOTH_WALK1" ) || !player.jkxHoldAnim() ) { return; }
    if ( !player.jkxPlayUpperAnim( "BOTH_RUN1" ) || !player.jkxHoldUpperAnim() ) { return; }
    if ( player.jkxPlayLowerAnim( "NONEXISTENT_CLIP" ) ) { return; }
    if ( player.jkxMatchAnimBoth( "BOTH_WALK1" ) != 1 ) { return; }
    if ( player.getFloatKey( "anim_hold_until" ) != -1 || player.getFloatKey( "anim_hold_legs_until" ) != -1 ) { return; }
    sys.println( "TITLE_PLAYER_SPLIT" );
}
void checkRelease() {
    entity player = sys.getEntity( "player1" );
    if ( player.getFloatKey( "anim_hold_until" ) != -1 || player.getFloatKey( "anim_hold_legs_until" ) != -1 ) { return; }
    if ( !player.jkxPlayLowerAnim( "BOTH_RUN1" ) || player.jkxMatchAnimBoth( "BOTH_RUN1" ) != 1 ) { return; }
    if ( player.getFloatKey( "anim_hold_legs_until" ) <= 0 ) { return; }
    if ( !player.jkxSetActor( "SET_ANIM_HOLDTIME_LOWER", 80 ) ) { return; }
    sys.wait( 0.2 );
    if ( player.getFloatKey( "anim_hold_legs_until" ) || player.getFloatKey( "anim_hold_until" ) != -1 ) { return; }
    if ( player.getKey( "body_torso" ) != "BOTH_RUN1" ) { return; }
    if ( !player.jkxSetActor( "SET_ANIM_HOLDTIME_UPPER", 0 ) || player.getFloatKey( "anim_hold_until" ) ) { return; }
    sys.println( "TITLE_PLAYER_RELEASE_OK" );
}
}
"""

CALLBACK = PLAYER_CHANNELS + """scriptEvent float jkxStartNavGoal( string goal );
scriptEvent float jkxNavGoalStatus( string goal );
scriptEvent float jkxMakeNonSolid();
scriptEvent float jkxSetInvisible( float invisible );
scriptEvent float jkxSetScriptActorValue( string field, float value );
scriptEvent float jkxTestFloatVar( string name, float comparison, float value );
scriptEvent float jkxTrySolid();
scriptEvent float jkxRetrySolid();
scriptEvent float jkxCameraVector( float pan, vector destination, float seconds );
namespace jk3 {
void checkPlayerSpeed() {
    // All requests share a tick. Compare to the same unscaled clips without
    // assuming their imported lengths or reading the unscaled client clock.
    entity player = sys.getEntity( "player1" );
    string rank = player.getKey( "force_speed_level" );
    string until = player.getKey( "force_speed_until" );
    player.setKey( "force_speed_until", "0" );
    if ( !player.playBodyAnim( "BOTH_FORCELONGLEAP_START" ) ) { return; }
    float normalLeap = player.getFloatKey( "anim_hold_until" );
    if ( !player.playBodyAnim( "BOTH_STAND1" ) ) { return; }
    float normalStand = player.getFloatKey( "anim_hold_legs_until" );
    if ( !player.jkxSetActor( "SET_ANIM_HOLDTIME_BOTH", 5000 ) ) { return; }
    float now = player.getFloatKey( "anim_hold_until" ) - 5000;
    player.setKey( "force_speed_level", "2" );
    player.setKey( "force_speed_until", "600000" );
    float entered = player.playBodyAnim( "BOTH_FORCELONGLEAP_START" );
    float upper = player.getFloatKey( "anim_hold_until" );
    float lower = player.getFloatKey( "anim_hold_legs_until" );
    float left = player.jkxPlayLowerAnim( "BOTH_STAND1" );
    float stand = player.getFloatKey( "anim_hold_legs_until" );
    player.setKey( "force_speed_level", rank );
    player.setKey( "force_speed_until", until );
    if ( !entered || !left || upper != lower || upper <= now || normalStand <= now ) { return; }
    if ( upper != player.getFloatKey( "anim_hold_until" ) || stand != normalStand ) { return; }
    float delta = normalLeap - now - (upper - now) * 2;
    if ( delta < -1 || delta > 1 || !player.jkxSetActor( "SET_ANIM_HOLDTIME_BOTH", 0 ) ) { return; }
    sys.println( "TITLE_PLAYER_LEAP_CLOCK" );
}
void checkNPCSpeed( entity actor, float rate ) {
    // All reads occur on one simulation tick. Use an explicit hold as the clock
    // reference, since sys.getTime() reads realClientTime instead of game time.
    entity player = sys.getEntity( "player1" );
    string rank = player.getKey( "force_speed_level" );
    string until = player.getKey( "force_speed_until" );
    string actorUntil = actor.getKey( "force_speed_until" );
    actor.setKey( "force_speed_until", "0" );
    if ( !actor.playBodyAnim( "BOTH_STAND1" ) ) { return; }
    float normalEnd = actor.getFloatKey( "anim_hold_until" );
    if ( !actor.jkxSetActor( "SET_ANIM_HOLDTIME_BOTH", 5000 ) ) { return; }
    float now = actor.getFloatKey( "anim_hold_until" ) - 5000;
    player.setKey( "force_speed_level", "2" );
    player.setKey( "force_speed_until", "600000" );
    actor.setKey( "force_speed_until", "600000" );
    float accepted = actor.playBodyAnim( "BOTH_STAND1" );
    float upper = actor.getFloatKey( "anim_hold_until" );
    float lower = actor.getFloatKey( "anim_hold_legs_until" );
    float legs = actor.jkxPlayLowerAnim( "BOTH_STAND1" );
    player.setKey( "force_speed_level", rank );
    player.setKey( "force_speed_until", until );
    actor.setKey( "force_speed_until", actorUntil );
    if ( !accepted || !legs || upper != lower || upper <= now || normalEnd <= now ) { return; }
    if ( upper != actor.getFloatKey( "anim_hold_until" ) || lower != actor.getFloatKey( "anim_hold_legs_until" ) ) { return; }
    float delta = normalEnd - now - (upper - now) * rate;
    if ( delta < -1 || delta > 1 || !actor.jkxSetActor( "SET_ANIM_HOLDTIME_BOTH", 0 ) ) { return; }
    sys.println( "TITLE_NPC_SPEED " + actor.getName() );
}
void prepare() {
    entity visitor = sys.getEntity( "visitor" );
    entity resident = sys.getEntity( "resident" );
    visitor.jkxSetActor( "SET_IGNOREENEMIES", 1 );
    resident.jkxSetActor( "SET_IGNOREENEMIES", 1 );
    if ( !resident.playBodyAnim( "BOTH_PLAYER_PA_1" ) ) { return; }
    if ( resident.playBodyAnim( "BOTH_STAND1" ) ) { return; }
    if ( !resident.playBodyAnim( "BOTH_PLAYER_PA_3_FLY" ) ) { return; }
    if ( !resident.jkxSetActor( "SET_ANIM_HOLDTIME_BOTH", 0 ) ) { return; }
    sys.println( "TITLE_LOCK_OK" );
    checkNPCSpeed( visitor, 1 );
    checkNPCSpeed( resident, 2 );
    checkPlayerSpeed();
    if ( !visitor.playBodyAnim( "BOTH_STAND1" ) || !resident.playBodyAnim( "BOTH_STAND1" ) ) { return; }
    if ( !visitor.jkxSetActor( "SET_ANIM_HOLDTIME_BOTH", -1 ) ) { return; }
    if ( !visitor.jkxSetActor( "SET_ANIM_HOLDTIME_LOWER", 80 ) ) { return; }
    if ( !resident.jkxSetActor( "SET_ANIM_HOLDTIME_BOTH", -1 ) ) { return; }
    if ( !resident.jkxPlayLowerAnim( "BOTH_STAND1TO2" ) ) { return; }
    entity invalid = sys.getEntity( "title_invalid" );
    entity player = sys.getEntity( "player1" );
    if ( !player.jkxPlayUpperAnim( "BOTH_PLAYER_PA_1" ) ) { return; }
    if ( player.jkxPlayUpperAnim( "BOTH_RUN1" ) || !player.playBodyAnim( "BOTH_WALK1" ) ) { return; }
    if ( player.jkxMatchAnimBoth( "BOTH_WALK1" ) != 1 || player.getKey( "anim_hold_torso_clip" ) != "BOTH_PLAYER_PA_1" ) { return; }
    if ( !player.jkxSetActor( "SET_ANIM_HOLDTIME_BOTH", 0 ) || !player.jkxPlayUpperAnim( "BOTH_WALK1" ) ) { return; }
    sys.println( "TITLE_PLAYER_LOCK_OK" );
    if ( !invalid || invalid.jkxMatchAnimBoth( "BOTH_STAND1" ) != -1 ) { return; }
    if ( player.jkxMatchAnimBoth( "NONEXISTENT_CLIP" ) != 0 ) { return; }
    if ( visitor.jkxMatchAnimBoth( "both_stand1" ) != 1 ) { return; }
    if ( resident.jkxMatchAnimBoth( "both_Stand1TO2" ) != 1 || resident.jkxMatchAnimBoth( "BOTH_STAND1" ) != 0 ) { return; }
    sys.println( "TITLE_ANIM_QUERY_OK" );
    if ( resident.getFloatKey( "anim_hold_until" ) != -1 || resident.getFloatKey( "anim_hold_legs_until" ) <= 0 ) { return; }
    if ( !resident.jkxSetActor( "SET_ANIM_HOLDTIME_LOWER", -1 ) ) { return; }
    if ( !resident.jkxSetActor( "SET_ANIM_HOLDTIME_UPPER", 80 ) ) { return; }
    sys.wait( 0.25 );
    if ( visitor.getFloatKey( "anim_hold_until" ) != -1 || visitor.getFloatKey( "anim_hold_legs_until" ) ) { return; }
    if ( resident.getFloatKey( "anim_hold_legs_until" ) != -1 || resident.getFloatKey( "anim_hold_until" ) ) { return; }
    if ( !visitor.jkxSetActor( "SET_ANIM_HOLDTIME_UPPER", 0 ) ) { return; }
    if ( !resident.jkxSetActor( "SET_ANIM_HOLDTIME_LOWER", 0 ) ) { return; }
    if ( visitor.getFloatKey( "anim_hold_until" ) || resident.getFloatKey( "anim_hold_legs_until" ) ) { return; }
    sys.println( "TITLE_CHANNELS_OK" );
}
void reportMovingHolds( entity actor ) {
    sys.println( "TITLE_HOLD_STATE " + actor.getName() + " origin=" + actor.getOrigin() +
                 " upper=" + actor.getFloatKey( "anim_hold_until" ) +
                 " lower=" + actor.getFloatKey( "anim_hold_legs_until" ) );
}
void startMovingHolds() {
    entity visitor = sys.getEntity( "visitor" );
    entity resident = sys.getEntity( "resident" );
    // Both command orders must keep the original navigation task alive.
    if ( !visitor.jkxPlayUpperAnim( "BOTH_STAND1" ) ) { return; }
    if ( !visitor.jkxSetActor( "SET_ANIM_HOLDTIME_UPPER", -1 ) ) { return; }
    if ( visitor.jkxStartNavGoal( "resident" ) != 0 ) { return; }
    if ( resident.jkxStartNavGoal( "visitor" ) != 0 ) { return; }
    if ( !resident.jkxPlayUpperAnim( "BOTH_STAND1" ) ) { return; }
    if ( !resident.jkxSetActor( "SET_ANIM_HOLDTIME_UPPER", -1 ) ) { return; }
    if ( !visitor.getFloatKey( "anim_hold_upper" ) || !resident.getFloatKey( "anim_hold_upper" ) ) { return; }
    if ( visitor.jkxNavGoalStatus( "resident" ) != 0 || resident.jkxNavGoalStatus( "visitor" ) != 0 ) { return; }
    reportMovingHolds( visitor );
    reportMovingHolds( resident );
    sys.println( "TITLE_HOLDS_MOVING" );
}
void finishMovingHolds() {
    entity visitor = sys.getEntity( "visitor" );
    entity resident = sys.getEntity( "resident" );
    float visitorStatus = visitor.jkxNavGoalStatus( "resident" );
    float residentStatus = resident.jkxNavGoalStatus( "visitor" );
    sys.println( "TITLE_HOLD_RESUME visitor=" + visitorStatus + " resident=" + residentStatus );
    while ( visitorStatus == 0 || residentStatus == 0 ) {
        sys.waitFrame();
        visitorStatus = visitor.jkxNavGoalStatus( "resident" );
        residentStatus = resident.jkxNavGoalStatus( "visitor" );
    }
    sys.println( "TITLE_HOLD_RESULT visitor=" + visitorStatus + " resident=" + residentStatus );
    reportMovingHolds( visitor );
    reportMovingHolds( resident );
    if ( visitorStatus != 1 || residentStatus != 1 ) { return; }
    if ( visitor.getFloatKey( "anim_hold_until" ) != -1 || resident.getFloatKey( "anim_hold_until" ) != -1 ) { return; }
    if ( visitor.getFloatKey( "anim_hold_legs_until" ) || resident.getFloatKey( "anim_hold_legs_until" ) ) { return; }
    if ( !visitor.jkxSetActor( "SET_ANIM_HOLDTIME_UPPER", 80 ) ) { return; }
    if ( !resident.jkxSetActor( "SET_ANIM_HOLDTIME_UPPER", 0 ) ) { return; }
    if ( visitor.getFloatKey( "anim_hold_until" ) <= 0 || resident.getFloatKey( "anim_hold_until" ) ) { return; }
    sys.wait( 0.2 );
    if ( visitor.getFloatKey( "anim_hold_until" ) ) { return; }
    sys.println( "TITLE_HOLDS_ARRIVED" );
}
void prepareDeath() {
    entity player = sys.getEntity( "player1" );
    if ( !player.jkxObjective( "YAVIN1_OBJ2", 1 ) || !player.jkxObjective( "YAVIN1_OBJ2", 2 ) ) { return; }
    if ( !player.jkxObjective( "T2_RANCOR_OBJ2", 1 ) ) { return; }
    if ( !player.jkxObjective( "YAVIN1_OBJ1", 1 ) || !player.jkxObjective( "YAVIN1_OBJ1", 0 ) ) { return; }
    sys.println( "TITLE_DEATH_READY" );
}
void checkDeath() {
    entity player = sys.getEntity( "player1" );
    if ( player.getHealth() > 0 ) { return; }
    sys.println( "TITLE_PLAYER_DEAD" );
    if ( player.getFloatKey( "obj_YAVIN1_OBJ2" ) != 3 || player.getFloatKey( "obj_YAVIN1_OBJ1" ) != 0 ) { return; }
    if ( player.getFloatKey( "obj_T2_RANCOR_OBJ2" ) != 5 ) { return; }
    if ( player.getFloatKey( "obj_initialized" ) != 1 || player.getFloatKey( "obj_alignment" ) != 2 ) { return; }
    sys.println( "TITLE_DEATH_OBJECTIVES_OK" );
}
void cinematicRequests() {
    entity actor = sys.getEntity( "resident" );
    entity player = sys.getEntity( "player1" );
    if ( !actor.jkxObjective( "YAVIN1_OBJ2", 1 ) ) { return; }
    if ( player.getFloatKey( "obj_YAVIN1_OBJ2" ) != 1 ) { return; }
    if ( !actor.jkxObjective( "YAVIN1_OBJ2", 2 ) ) { return; }
    if ( player.getFloatKey( "obj_YAVIN1_OBJ2" ) != 3 ) { return; }
    if ( !actor.jkxObjective( "T2_RANCOR_OBJ2", 1 ) ) { return; }
    if ( !actor.jkxObjective( "T2_RANCOR_OBJ2", 5 ) ) { return; }
    if ( player.getFloatKey( "obj_T2_RANCOR_OBJ2" ) != 5 || player.getHealth() <= 0 ) { return; }
    if ( !actor.jkxObjective( "T2_RANCOR_OBJ2", 1 ) ) { return; }
    if ( player.getFloatKey( "obj_T2_RANCOR_OBJ2" ) != 1 ) { return; }
    player.setKey( "pending_objective_notice", "0" );
    if ( !actor.jkxObjective( "LIGHTSIDE_OBJ", 6 ) ) { return; }
    if ( player.getFloatKey( "obj_alignment" ) != 1 || player.getFloatKey( "pending_objective_notice" ) ) { return; }
    if ( !actor.jkxObjective( "LIGHTSIDE_OBJ", 5 ) ) { return; }
    if ( player.getFloatKey( "obj_alignment" ) != 2 ) { return; }
    sys.println( "TITLE_ALIGNMENT_OK" );
    if ( actor.jkxObjective( "KEJIM_POST_OBJ1", 1 ) ) { return; }
    if ( !actor.setNamedLeader( "player" ) ) { return; }
    if ( !actor.jkxSetActor( "SET_LEADER", 0 ) ) { return; }
    sys.println( "TITLE_OBJECTIVES_OK" );
    if ( !actor.jkxSetActor( "SET_NO_PVS_CULL", 1 ) ) { return; }
    if ( !actor.jkxSetActor( "SET_RENDER_CULL_RADIUS", 1000 ) ) { return; }
    if ( actor.getFloatKey( "render_cull_radius" ) != 1000 ) { return; }
    if ( !actor.jkxSetActor( "SET_NO_PVS_CULL", 0 ) ) { return; }
    if ( !actor.jkxSetActor( "SET_RENDER_CULL_RADIUS", 0 ) ) { return; }
    if ( actor.getFloatKey( "render_cull_radius" ) || actor.getKey( "broadcast_previous_never_dormant" ) != "" ) { return; }
    if ( !actor.jkxSetActor( "SET_MORELIGHT", 1 ) || actor.jkxTestFloatVar( "SET_MORELIGHT", 17, 4 ) != 1 ) { return; }
    if ( actor.getFloatKey( "actor_fill_material" ) && actor.getShaderParm( 10 ) <= 0 ) { return; }
    if ( !actor.jkxSetActor( "SET_MORELIGHT", 0 ) || actor.jkxTestFloatVar( "SET_MORELIGHT", 17, 0 ) != 1 ) { return; }
    if ( actor.getFloatKey( "actor_fill_material" ) && actor.getShaderParm( 10 ) != 0 ) { return; }
    if ( !actor.jkxSetScriptActorValue( "SET_VAMPIRE", 1 ) || actor.isHidden() ) { return; }
    if ( actor.jkxTestFloatVar( "SET_VAMPIRE", 17, 1 ) != 1 ) { return; }
    if ( !actor.jkxSetScriptActorValue( "SET_VAMPIRE", 0 ) || actor.jkxTestFloatVar( "SET_VAMPIRE", 17, 0 ) != 1 ) { return; }
    sys.println( "TITLE_RENDER_FLAGS_OK" );
    entity fixture = sys.getEntity( "q3_ref_tag_fixture" );
    if ( !fixture.jkxMakeNonSolid() ) { return; }
    if ( !actor.jkxSetInvisible( 1 ) || !actor.isHidden() ) { return; }
    if ( !actor.jkxSetInvisible( 0 ) || actor.isHidden() ) { return; }
    vector clearPosition = actor.getOrigin();
    actor.setOrigin( player.getOrigin() );
    if ( actor.jkxTrySolid() != 0 ) { return; }
    if ( actor.jkxRetrySolid() != 0 ) { return; }
    actor.setOrigin( clearPosition );
    if ( actor.jkxRetrySolid() != 1 ) { return; }
    if ( actor.jkxTrySolid() != 1 ) { return; }
    sys.println( "TITLE_SOLID_OK" );
    if ( !sys.jkxCameraBegin( "", 90 ) ) { return; }
    if ( !sys.jkxCameraVector( 0, '304 -4848 510', 0 ) ) { return; }
    if ( !sys.jkxCameraBegin( "fixture", 90 ) ) { return; }
    if ( !sys.jkxCameraMove( "title_heading", 0 ) ) { return; }
    if ( !sys.jkxCameraPan( "title_heading", 0 ) ) { return; }
    if ( !sys.jkxCameraVector( 0, '304 -4848 510', 0.1 ) ) { return; }
    if ( !sys.jkxCameraVector( 1, '0 90 0', 0.1 ) ) { return; }
    sys.wait( 0.2 );
    sys.firstPerson();
    sys.println( "TITLE_CAMERA_OK" );
}
void pending( entity actor ) {
    sys.println( "TITLE_PENDING " + actor.getName() );
    sys.wait( 0.6 );
    sys.println( "TITLE_STALE " + actor.getName() );
}
void acknowledge( entity actor ) {
    if ( actor.playBodyAnim( "BOTH_STAND1" ) ) {
        sys.println( "TITLE_ANIM " + actor.getName() );
    }
    sys.wait( 0.3 );
    string goal = "visitor";
    if ( actor.getName() == "visitor" ) { goal = "resident"; }
    float status = actor.jkxStartNavGoal( goal );
    while ( status == 0 ) {
        sys.waitFrame();
        status = actor.jkxNavGoalStatus( goal );
    }
    if ( status > 0 ) {
        sys.println( "TITLE_NAV " + actor.getName() );
    }
    sys.println( "TITLE_CALLBACK " + actor.getName() );
    actor.setKey( "script_walk_speed", actor.getKey( "walk_speed" ) );
    actor.setKey( "script_run_speed", actor.getKey( "run_speed" ) );
    actor.jkxSetActor( "SET_IGNOREENEMIES", 0 );
    // The test pair must fight each other, even with other allies in view.
    actor.setEnemy( sys.getEntity( goal ) );
}
void exercise() {
    entity owner = sys.getEntity( "player1" );
    owner.jkxScriptSignal( "Check", 1 );
    owner.jkxScriptSignal( "Check", 1 );
    if ( owner.jkxScriptSignal( "check", 0 ) ) { return; }
    if ( !owner.jkxScriptSignal( "Check", 0 ) ) { return; }
    if ( owner.jkxScriptSignal( "Check", 0 ) ) { return; }
    sys.println( "TITLE_SIGNAL_OK" );
    // Yavin1b's start trigger already used the single-use player_setup runner.
    if ( owner.getKey( "saber_throw" ) != "1" || owner.getKey( "force_absorb_level" ) != "0" ) { return; }
    owner.setKey( "saber_throw", "0" );
    owner.useNamedTarget( "player_setup", "title_fixture:setup" );
    sys.wait( 0.2 );
    if ( owner.getKey( "saber_throw" ) == "0" ) {
        owner.setKey( "saber_throw", "1" );
        sys.println( "TITLE_SETUP_OK" );
    }
    owner.jkxAffect( "visitor", "jk3::pending", "title_fixture:pending1" );
    owner.jkxAffect( "resident", "jk3::pending", "title_fixture:pending2" );
    sys.wait( 0.15 );
    owner.jkxAffect( "visitor", "jk3::acknowledge", "title_fixture:1" );
    owner.jkxAffect( "resident", "jk3::acknowledge", "title_fixture:2" );
}
}
"""


def check_yavin_terrain(bsp, scene):
    """Match the two retail terrain shaders to their editable source sides, including unlinked ones."""
    data = bsp.read_bytes()
    if data[:4] != b"RBSP":
        raise ValueError(bsp)

    def lump(number, layout):
        offset, length = struct.unpack_from("<ii", data, 8 + 8 * number)
        return list(struct.iter_unpack(layout, data[offset:offset + length]))

    shaders = lump(1, "<64s8x")
    brushes = lump(8, "<iii")
    sides = lump(9, "<iii")
    text = scene.with_suffix(".map").read_text(encoding="utf-8")
    blocks = re.split(r"^// source brush (\d+)\s*$", text, flags=re.MULTILINE)
    converted = dict(zip(map(int, blocks[1::2]), blocks[2::2]))
    proc = scene.with_suffix(".proc").read_text(encoding="utf-8")
    for name in ("ground_Phong_vertex", "ground_grasssprite_Phong_vertex"):
        shader = next(i for i, (raw,) in enumerate(shaders)
                      if raw.rstrip(b"\0").decode() == "textures/yavin/" + name)
        material = f'"textures/jk3/yavin1_m{shader}/material"'
        total = 0
        for index, (first, count, _) in enumerate(brushes):
            expected = sum(q == shader for _, q, _ in sides[first:first + count])
            if expected and converted.get(index, "").count(material) != expected:
                raise RuntimeError(f"Incorrect {name} assignment on brush {index}")
            total += expected
        if not total or material not in proc:
            raise RuntimeError(f"Missing compiled {name}")
        print(name, total, "brush sides")

    # The retail bank and rock use ymix in the BSP and ymix_b on their MD3s.
    # Check actual transformed model vertices, independently of converter IDs.
    vertices = lump(10, "<3f68x")
    surfaces = lump(13, "<5i128x")
    expected = {}
    for number, (shader, _, kind, first, count) in enumerate(surfaces):
        if kind == 3 and shaders[shader][0].rstrip(bytes(1)) == b"models/map_objects/yavin/ymix" and count in (107, 121):
            expected[number] = vertices[first:first + count]
    if len(expected) != 19:
        raise ValueError("Unexpected retail Yavin bank and rock inventory")
    shuttles = {}
    for number, (shader, _, kind, first, count) in enumerate(surfaces):
        if kind == 3 and shaders[shader][0].rstrip(bytes(1)) == b"models/map_objects/ships/academy_cockpit":
            parts = surfaces[number:number + 12]
            shuttles[number] = ([point for _, _, _, start, size in parts for point in vertices[start:start + size]],
                                {f"textures/jk3/yavin1_m{part[0]}/material".encode() for part in parts})
    if len(shuttles) != 2:
        raise ValueError("Unexpected retail Academy shuttle inventory")
    for block in re.findall(r'"name" "baked_md3_\d+"[^}]*', text):
        fields = dict(re.findall(r'"(\w+)" "([^"]+)"', block))
        shuttle = fields["model"].startswith("models/jk3/map_objects/ships/academy_small_")
        if not shuttle and not fields["model"].startswith(("models/jk3/map_objects/yavin/y_bank_b", "models/jk3/map_objects/yavin/rock_b")):
            continue
        model = (scene.parents[2] / fields["model"]).read_bytes()
        offset = model.index(b"PNTS") + 4
        size, = struct.unpack_from(">I", model, offset)
        origin = list(map(float, fields["origin"].split()))
        axis = list(map(float, fields["rotation"].split()))
        points = [tuple(origin[i] + x * axis[i] + y * axis[i + 3] + z * axis[i + 6] for i in range(3))
                  for x, z, y in struct.iter_unpack(">3f", model[offset + 4:offset + 4 + size])]
        if shuttle:
            if fields.get("solid") != "0" or fields.get("noclipmodel") != "1":
                raise RuntimeError("Shuttle duplicates the BSP collision hull")
            for number, (retail, materials) in shuttles.items():
                if len(points) == len(retail) and all(math.dist(p, q) < 0.001 for p, q in zip(points, retail)):
                    if any(tag not in model for tag in materials):
                        raise RuntimeError(f"Missing material on shuttle {number}")
                    print("Shuttle", number, len(points) // 3, "triangles", len(materials), "materials")
                    del shuttles[number]
                    break
            else:
                raise RuntimeError("Unexpected shuttle geometry")
            continue
        for number, retail in expected.items():
            if len(points) == len(retail) and all(any(math.dist(p, q) <= 0.03125 for q in points) for p in retail):
                del expected[number]
                break
    if expected:
        raise RuntimeError(f"Missing retail bank or rock placements {sorted(expected)}")
    print("19 bank and rock placements verified")
    if shuttles:
        raise RuntimeError(f"Missing Academy shuttle surfaces {sorted(shuttles)}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--q4", type=Path, required=True)
    parser.add_argument("--switch", action="store_true")
    parser.add_argument("--terrain-bsp", type=Path, help="Check the staged ground against the original Yavin1 RBSP")
    args = parser.parse_args()
    if args.terrain_bsp:
        check_yavin_terrain(args.terrain_bsp, RUNTIME / "jkx/maps/jk3/yavin1")
    cfg = PROFILE / "jkx/configs/academy_check.cfg"
    fixture = PROFILE / "jkx/configs/academy_check.script"
    pit_fixture = PROFILE / "jkx/configs/player_channels.script"
    label = "title-switch" if args.switch else "title-mixed"
    commands = ["com_showFPS 1", "com_showLightCount 1", "com_skipLoadingContinue 1", "developer 1", "set g_char_model jedi_tf",
                "set g_char_skin_head head_a1", "set g_char_skin_torso torso_a1", "set g_char_skin_legs lower_a1"]
    if args.switch:
        commands += ["cg_hudStyle classic", "devmap jk2/kejim_post", "wait 200", "r_useLightGrid", "testMission player1"]
    commands += [
        "devmap jk3/yavin1b", "waitMsec 9300", "r_useLightGrid", "testMission player1", "getviewpos",
        "openq4_testInput 1150 forward 127", "waitMsec 1350", "openq4_testInput 0", "getviewpos",
        "testMission player1", "notarget", "god",
        "spawn script_runner name title_invalid",
        # Cross the Yavin slope along its contour. Luke must keep closing
        # until the Academy pursuer (+24 Z) can reach its 64-unit goal.
        'spawn luke name visitor navgoal_radius 64 navgoal_name visitor source_script_targetname visitor title jk2 origin "272 -4544 284" angle 0 script_walk_speed 125 script_run_speed 125',
        'spawn academy_reborn name resident navgoal_radius 56 navgoal_name resident source_script_targetname resident origin "384 -4544 284" angle 180 script_walk_speed 40 script_run_speed 40',
        "testMission call jk3::prepare configs/academy_check.script",
        "waitMsec 450", "testMission visitor", "testMission resident",
        "testMission call playerChannels::beginSplit", "wait 4", "testMission player1",
        "testMission call jk3::startMovingHolds configs/academy_check.script", "wait 1",
    ]
    if args.switch:
        commands += ["saveGame academy_titles", "wait 20", "loadGame academy_titles", "wait 60",
                     "testMission player1", "testMission visitor", "testMission resident"]
    commands += [
        "testMission call playerChannels::checkRelease", "waitMsec 400",
        "testMission call jk3::finishMovingHolds configs/academy_check.script", "waitMsec 2500", "echo TITLE_HOLDS_END",
        *TAG_FIXTURE,
        "testMission call jk3::cinematicRequests configs/academy_check.script", "waitMsec 450",
        "testMission call jk3::exercise configs/academy_check.script", "wait 30",
        "testMission visitor", "testMission resident", "waitMsec 12000", "testMission visitor", "testMission resident",
    ]
    if args.switch:
        commands += ["echo ACADEMY_WEAPONS", "give weaponnum 2", "give weaponnum 13", "testMission player1",
                     "give weaponnum 17", "give weaponnum 18", "wait 15", "testMission player1",
                     # Inventory replaces the Force strip. Sample each before the title reset.
                     "echo TITLE_RESET_START", "selectedForcePower invalid", "testMission player1",
                     "testMission call playerChannels::prepareDeparture", "wait 5", "selectedForcePower push",
                     "forceNext", "testMission player1", "invprev", "wait 2", "invprev", "wait 5",
                     "testMission call playerChannels::beginSplit",
                     "wait 4", "testMission player1", "selectedForcePower sight", "testMission player1",
                     "devmap jk2/pit", "wait 150", "testMission player1", "testMission tavion",
                     "testMission call playerChannels::beginSplit configs/player_channels.script", "wait 4", "testMission player1",
                     "testMission call playerChannels::checkRelease", "waitMsec 400",
                     *TAG_FIXTURE,
                     "selectedForcePower push", "devmap jk2/pit2", "wait 150", "testMission player1", "testMission tavion"]
    else:
        commands += ["testMission call jk3::prepareDeath configs/academy_check.script", "wait 4", "kill", "wait 3",
                     "testMission call jk3::checkDeath configs/academy_check.script", "wait 4"]
    commands += ["echo TITLE_CHECK_DONE", "quit", ""]
    if cfg.exists() or fixture.exists() or (args.switch and pit_fixture.exists()):
        raise FileExistsError("Title fixture already present")
    (PROFILE / f"{label}-process.log").unlink(missing_ok=True)
    try:
        fixture.write_text(CALLBACK, encoding="ascii")
        if args.switch:
            pit_fixture.write_text(PLAYER_CHANNELS, encoding="ascii")
        cfg.write_text("\n".join(commands), encoding="ascii")
        log = native_run(RUNTIME / "jkx.exe", RUNTIME, args.q4.resolve(strict=True),
                         PROFILE, ROOT / ".tmp/jkx/runtime-cache", label, ["+exec", "configs/" + cfg.name],
                         420, visible=True)
    finally:
        fixture.unlink(missing_ok=True)
        if args.switch:
            pit_fixture.unlink(missing_ok=True)
        cfg.unlink(missing_ok=True)
    print(PROFILE / f"jkx/logs/{label}.log")
    for marker in ["TITLE_NPC_SPEED visitor", "TITLE_NPC_SPEED resident", "TITLE_PLAYER_LEAP_CLOCK",
                   "TITLE_LOCK_OK", "TITLE_ANIM_QUERY_OK", "TITLE_CHANNELS_OK", "TITLE_SOLID_OK", "TITLE_ALIGNMENT_OK", "TITLE_OBJECTIVES_OK", "TITLE_RENDER_FLAGS_OK", "TITLE_CAMERA_OK", "TITLE_CHECK_DONE", "TITLE_SIGNAL_OK", "TITLE_SETUP_OK", "TITLE_CALLBACK visitor", "TITLE_CALLBACK resident",
                   "name=visitor mission=jk3 effective=jk2", "name=resident mission=jk3 effective=jk3",
                   "name=player1 mission=jk3 effective=jk3 model=jedi_tf_model"]:
        if marker not in log:
            raise RuntimeError(f"Missing {marker}")
    if not args.switch:
        for marker in ("TITLE_DEATH_READY", "TITLE_PLAYER_DEAD", "TITLE_DEATH_OBJECTIVES_OK"):
            if marker not in log:
                raise RuntimeError(f"Missing {marker}")
    if args.switch and re.findall(r"Mission title (jk[23]) map ", log) != ["jk2", "jk3", "jk3", "jk2", "jk2"]:
        raise RuntimeError("Unexpected mission sequence")
    grids = re.findall(r'"r_useLightGrid" is:"(\d+)"', log)
    if grids != (["1", "1"] if args.switch else ["1"]):
        raise RuntimeError(f"Baked grid sampling disabled or absent: {grids}")
    expected = ["jk3/yavin1b"]
    if args.switch:
        expected.append("jk2/kejim_post")
    for level in expected:
        pack = re.search(rf"Loaded light-grid pack maps/{level}\.lightgridpack: \d+ areas, (\d+)/(\d+) chunks", log)
        if not pack or int(pack[1]) == 0 or pack[1] != pack[2]:
            raise RuntimeError(f"Incomplete grid pack for {level}")
    scene = log.split("Mission title jk3 map maps/jk3/yavin1b")
    if len(scene) != (3 if args.switch else 2):
        raise RuntimeError("Missing Academy initialization")
    samples = re.findall(r"testMission: name=player1 .*?origin=\(([^)]+)\)", scene[1])
    if len(samples) < 2:
        raise RuntimeError("Missing player position samples")
    start, end = [list(map(float, sample.split())) for sample in samples[:2]]
    print("Forward input", start, "->", end)
    if abs(end[1] - start[1]) < 32:
        raise RuntimeError("No substantial forward movement")
    exchange = scene[-1].split("Mission title jk2 map")[0]
    if "TITLE_TAG_LOOKUP_OK" not in exchange:
        raise RuntimeError("Academy failed to distinguish static ICARUS tags from actor navigation aliases")
    split_pose = r"testMissionAnim: name=player1 .*?legsClip=BOTH_WALK1 torsoClip=BOTH_RUN1\b"
    if "TITLE_PLAYER_LOCK_OK" not in scene[1] or "TITLE_PLAYER_SPLIT" not in scene[1] or not re.search(split_pose, scene[1]):
        raise RuntimeError("Academy script failed to lock the upper channel or play independent player clips")
    if not re.search(split_pose, exchange) or "TITLE_PLAYER_RELEASE_OK" not in exchange:
        raise RuntimeError("Academy player channel pose or release lost across the hold")
    # Later AFFECT callbacks issue new goals to the same actors.
    holds, boundary, _ = exchange.partition("TITLE_HOLDS_END")
    evidence = re.findall(r"^TITLE_HOLD.*$", log, re.M)
    print("Moving holds", evidence)
    if "TITLE_HOLDS_MOVING" not in scene[1] or not boundary or "TITLE_HOLDS_ARRIVED" not in holds:
        raise RuntimeError(f"Independent torso or navigation task lost across movement and restore: {evidence}")
    damaged = False
    for fighter in ("visitor", "resident"):
        health = re.findall(rf"testMission: name={fighter} health=(-?\d+)", exchange)
        print(fighter, "health samples", health)
        if len(health) < 2:
            raise RuntimeError(f"No combat samples for {fighter}")
        damaged |= int(health[-1]) < int(health[0])
    if not damaged:
        raise RuntimeError("No mixed-title damage after scripted navigation")
    if args.switch:
        if "Saved 'academy_titles'" not in scene[1]:
            raise RuntimeError("Missing save")
        restored = scene[2].split("Mission title jk2 map")[0]
        for actor, title in (("visitor", "jk2"), ("resident", "jk3"), ("player1", "jk3")):
            if f"name={actor} mission=jk3 effective={title}" not in restored:
                raise RuntimeError(f"Missing restored identity for {actor}")
        grants, departure = restored.split("ACADEMY_WEAPONS")[-1].split("TITLE_RESET_START")
        client = (r"testMissionClient: force=(\w+) binding=(\w+) item=(\d+) forceEnd=(\d+) "
                  r"itemEnd=(\d+) torsoHold=(-?\d+) legsHold=(-?\d+)")
        fallback, force, primed, leaving = re.findall(client, departure)
        _, force_time, item_time, now = map(int, re.findall(r"testMissionPlayer: name=player1 armor=\d+ time=(\d+)", departure))
        print("Academy selector clocks", (force_time, force[3:5]), (item_time, primed[3:5]), (now, leaving[3:5]))
        if (fallback[:2] != ("absorb", "invalid") or force[:2] != ("pull", "push")
                or int(force[3]) <= force_time or force[4] != "0"
                or primed[:4] != ("pull", "push", "3", "0") or int(primed[4]) <= item_time
                or leaving[:4] != ("sight", "sight", "3", "0") or int(leaving[4]) <= now
                or leaving[5:] != ("-1", "-1") or not re.search(split_pose, departure)):
            raise RuntimeError(f"Academy client reset precondition failed: {fallback} {force} {primed} {leaving}")
        inventory = r"testMissionPlayer: name=player1 armor=(\d+) time=\d+ weapon=-?\d+ weapons=(\d+)"
        initial = re.findall(inventory, scene[1])[0]
        before, after = re.findall(inventory, grants)
        if before != (initial[0], str(int(initial[1]) | (1 << 13) | (1 << 14))) or int(after[1]) != int(before[1]) | (1 << 12) | 1:
            raise RuntimeError(f"Wrong Academy grants {initial} {before} {after}")
        for arena in ("pit", "pit2"):
            segment = log.split(f"Mission title jk2 map maps/jk2/{arena}\n")[-1].split("Mission title ")[0]
            if arena == "pit" and "TITLE_TAG_LOOKUP_OK" not in segment:
                raise RuntimeError("Outcast failed to resolve ICARUS marker angles, raised position or reference tag")
            if arena == "pit" and ("TITLE_PLAYER_SPLIT" not in segment or not re.search(split_pose, segment)
                                   or "TITLE_PLAYER_RELEASE_OK" not in segment):
                raise RuntimeError("Outcast player failed to play and release independent channel poses")
            if "name=player1 mission=jk2 effective=jk2 model=kyle_saber_style_model" not in segment:
                raise RuntimeError(f"Missing Outcast player in {arena}")
            fresh = re.findall(client, segment)[0]
            binding = ("heal", "sight") if arena == "pit" else ("push", "push")
            weapon = re.findall(r"testMissionPlayer: name=player1 .*? weapon=(-?\d+)", segment)[0]
            if fresh != (*binding, "0", "0", "0", "0", "0") or weapon != "2":
                raise RuntimeError(f"Client reset failed on {arena}: {fresh} weapon={weapon}")
            armor, weapons = re.findall(inventory, segment)[0]
            print(arena, "armor", armor, "weapon bits", weapons)
            if int(weapons) & (1 << 12):
                raise RuntimeError(f"Academy baton carried into {arena}")
    for actor in ("visitor", "resident"):
        for event in ("PENDING", "ANIM", "NAV", "CALLBACK"):
            if f"TITLE_{event} {actor}" not in exchange:
                raise RuntimeError(f"Missing {event} on {actor}")
    if "TITLE_STALE " in log:
        raise RuntimeError("Replaced AFFECT resumed after cancellation")
    if "ERROR:" in log:
        raise RuntimeError("Engine reported an error")


if __name__ == "__main__":
    main()
