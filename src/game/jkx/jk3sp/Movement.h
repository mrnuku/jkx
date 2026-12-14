#pragma once

// Academy SP PM_CheckJump, PM_SaberAttackForMovement and G_TryingCartwheel.
namespace jkx {
// Raven g_active.cpp ClientAlterSpeed. Player speed is integral before the next modifier.
inline int ClientAlterSpeedJK3( int style, bool saberAttack, bool spinning, bool saberInput, bool backward,
								bool running, bool grounded ) {
	int speed = 250;
	if ( saberAttack && backward ) {
		speed = static_cast<int>( speed * ( style == 1 ? 0.75f : style == 2 ? 0.60f : 0.45f ) );
	} else if ( spinning ) {
		speed /= 2;
	} else if ( saberInput && ( style == 2 || style == 3 ) ) {
		speed = static_cast<int>( speed * ( style == 2 ? 0.85f : 0.70f ) );
	}
	if ( backward && running && grounded ) {
		speed = static_cast<int>( speed * 0.75f );
	}
	return speed;
}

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
