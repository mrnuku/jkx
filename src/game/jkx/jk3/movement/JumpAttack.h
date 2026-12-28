// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
struct saberMotionJK3_t {
	int	 forward;
	bool jump;
};

// G_CheckClampUcmd and PmoveSingle delay both takeoffs until the legs
// reach the launch poses. The raised hull has separate, longer windows.
constexpr saberMotionJK3_t DualJumpMotion( int elapsed, int remaining ) {
	return { elapsed >= 250 && remaining >= 100 ? 127 : 0,
			 ( elapsed >= 400 && remaining >= 1600 ) || ( elapsed >= 950 && remaining >= 900 ) };
}

// Academy G_CheckClampUcmd and PM_CheckDualForwardJumpDuck let the player
// pass over an opponent during the two sideways parts of BOTH_JUMPATTACK6.
constexpr bool DualJumpWindow( int elapsed, int remaining ) {
	return ( elapsed >= 400 && remaining >= 1450 ) || ( elapsed >= 1100 && remaining >= 400 );
}

constexpr float dualJumpMins = 24.0f;

enum class fixMins_t {
	Expand,
	Lift,
	Retry,
	Crouch
};

// G_FixMins / PM_CheckFixMins. First expand toward the ground, then
// compensate for the obstructed part above. Keep the smaller hull only
// while the attack still has time to clear the obstruction.
constexpr fixMins_t FixMins( float downFraction, float upFraction, int remaining ) {
	if ( downFraction >= 1.0f ) {
		return fixMins_t::Expand;
	}
	if ( upFraction >= 1.0f ) {
		return fixMins_t::Lift;
	}
	return remaining > 200 ? fixMins_t::Retry : fixMins_t::Crouch;
}
} // namespace jkx
