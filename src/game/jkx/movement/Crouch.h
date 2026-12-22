#pragma once

namespace jkx {
// PM_CrouchAnim in the Academy campaign includes seated and kneeling poses.
inline bool CrouchPoseJK3( const char *clip ) {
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
										  "BOTH_ROLL_STAB",
										  "BOTH_STAND_TO_KNEEL",
										  "BOTH_KNEEL_TO_STAND",
										  "BOTH_TURNCROUCH1",
										  "BOTH_CROUCH4",
										  "BOTH_KNEES2",
										  "BOTH_KNEES2TO1" };
	for ( const char *name : crouch ) {
		if ( !idStr::Icmp( clip, name ) ) {
			return true;
		}
	}
	return false;
}
}
