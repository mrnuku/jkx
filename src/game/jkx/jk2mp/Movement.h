#pragma once

namespace jkx {
// Raven JK2MP bg_pmove.c, PM_CheckJump. The caller integrates velocity with Q4 physics.
constexpr float normalJumpVelocity = 225.0f;

inline float ForceJumpVelocity( int rank, float height, float speed, bool held, int now, int &power, int &drainTime,
								bool &levitating ) {
	static const float limits[]	   = { 32, 96, 192, 384 };
	static const float strengths[] = { 0, 420, 590, 840 };
	if ( rank < 1 || rank > 3 || speed <= 0 || height < 0 ) {
		return speed;
	}
	if ( levitating && drainTime < now ) {
		power	  = power >= 5 ? power - 5 : 0;
		drainTime = now + ( rank >= 2 ? 300 : 200 );
	}
	if ( height >= limits[ rank ] || ( height > limits[ 0 ] && ( !held || !power ) ) ) {
		return speed > normalJumpVelocity ? normalJumpVelocity : speed;
	}
	if ( height > limits[ 0 ] ) {
		levitating = true;
	}
	return normalJumpVelocity + ( limits[ rank ] - height ) / limits[ rank ] * strengths[ rank ] / 10;
}
}
