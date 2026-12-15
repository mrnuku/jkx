#pragma once

// Academy SP PM_CheckJump, PM_SaberAttackForMovement and G_TryingCartwheel.
namespace jkx {
// Academy PM_Footsteps selects RUNBACK2 even with the staff.
inline const char *SaberGaitJK3( int style, bool running, bool backward ) {
	if ( running ) {
		if ( backward ) {
			return "BOTH_RUNBACK2";
		}
		return style == 6 ? "BOTH_RUN_DUAL" : style == 7 ? "BOTH_RUN_STAFF" : "BOTH_RUN2";
	}
	if ( backward ) {
		return style == 6 ? "BOTH_WALKBACK_DUAL" : style == 7 ? "BOTH_WALKBACK_STAFF" : "BOTH_WALKBACK2";
	}
	return style == 6 ? "BOTH_WALK_DUAL" : style == 7 ? "BOTH_WALK_STAFF" : "BOTH_WALK2";
}


inline bool CanReboundJK3( int rank, int power, int airTime, float ascent, float verticalSpeed ) {
	// forceJumpHeightMax[3] - G_ForceWallJumpStrength() / 2
	return rank >= 3 && power > 10 && airTime > 250 && ascent < 250 && verticalSpeed > -1200;
}

inline bool WallRunSurfaceJK3( float normalZ ) {
	return normalZ >= 0.0f && normalZ <= 0.4f;
}

inline bool CanLongLeapJK3( int rank, int power, int speedAge, int forward, int right ) {
	return rank >= 3 && power >= 20 && speedAge >= 0 && speedAge <= 250 && forward > 0 && right == 0;
}

inline bool TryingCartwheelJK3( int rank, int right, bool attack, bool jumping, int airTime ) {
	return rank > 0 && right && attack && ( airTime < 0 ? jumping : airTime <= 50 );
}
}
