#pragma once

// Academy SP PM_CheckJump, PM_SaberAttackForMovement and G_TryingCartwheel.
namespace jkx {
inline bool RollPathJK3( bool blocked, bool unlockedDoor, bool glass, bool floor ) {
	return blocked ? unlockedDoor || glass : floor;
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
