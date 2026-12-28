// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
inline bool CartwheelPainPose( const char *pose ) {
	return !idStr::Icmp( pose, "BOTH_ARIAL_LEFT" ) || !idStr::Icmp( pose, "BOTH_ARIAL_RIGHT" ) ||
		   !idStr::Icmp( pose, "BOTH_ARIAL_F1" ) || !idStr::Icmp( pose, "BOTH_CARTWHEEL_LEFT" ) ||
		   !idStr::Icmp( pose, "BOTH_CARTWHEEL_RIGHT" );
}


// PM_CrouchAnim in the Academy campaign includes seated and kneeling poses.
inline bool CrouchPoseJK3( const char *clip, bool multiplayer = false ) {
	static const char *const crouch[] = { "BOTH_SIT1",
										  "BOTH_SIT2",
										  "BOTH_SIT3",
										  "BOTH_CROUCH1",
										  "BOTH_CROUCH1IDLE",
										  "BOTH_CROUCH1WALK",
										  "BOTH_CROUCH1WALKBACK",
										  "BOTH_CROUCH2TOSTAND1",
										  "BOTH_CROUCH3",
										  "BOTH_KNEES1",
										  "BOTH_CROUCHATTACKBACK1",
										  "BOTH_ROLL_STAB" };
	for ( const char *name : crouch ) {
		if ( !idStr::Icmp( clip, name ) ) {
			return true;
		}
	}
	// codemp BG_CrouchAnim ends at BOTH_ROLL_STAB.
	if ( multiplayer ) {
		return false;
	}
	const char *const campaign[] = { "BOTH_STAND_TO_KNEEL", "BOTH_KNEEL_TO_STAND", "BOTH_TURNCROUCH1",
									 "BOTH_CROUCH4",		"BOTH_KNEES2",		   "BOTH_KNEES2TO1" };
	for ( const char *name : campaign ) {
		if ( !idStr::Icmp( clip, name ) ) {
			return true;
		}
	}
	return false;
}
}
