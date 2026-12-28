// Copyright (C) 2026 JKX
#pragma once
#include "JumpMove.h"

namespace jkx {
enum class pushOffMP_t {
	Reject,
	ClearUp,
	Push
};

constexpr pushOffMP_t PushOffCommandMP( bool academy, bool grounded, int upmove, bool held, bool blocked ) {
	// Academy only tests the up command on the ground. PM_AirMove calls
	// PM_CheckJump even with the button released, before applying friction.
	if ( blocked || ( ( !academy || grounded ) && upmove < 10 ) ) {
		return pushOffMP_t::Reject;
	}
	return held ? pushOffMP_t::ClearUp : pushOffMP_t::Push;
}

constexpr float PushOffSpeedMP( float fraction ) {
	// Raven probes for something to shove off behind the player, but both
	// multiplayer releases also accept a clear trace at fraction one.
	return fraction <= 1.0f ? 2 * normalJumpVelocity : 0.0f;
}
}
