// Copyright (C) 2026 JKX
#pragma once
#include "JumpMove.h"
#include "../movement/Movement.h"

namespace jkx {
// PM_TryRoll uses the backwards-run flag for the sign. PmoveSingle
// updates it on every nonzero forward command, even when strafing.
constexpr jumpMove_t RollForDirectionMP( int forward, int right ) {
	return forward > 0	 ? jumpMove_t::RollForward
		   : forward < 0 ? jumpMove_t::RollBack
		   : right < 0	 ? jumpMove_t::RollLeft
		   : right > 0	 ? jumpMove_t::RollRight
						 : jumpMove_t::None;
}

constexpr bool RollAllowedMP( bool academy, int slot, bool saber, bool melee, bool busy, bool starting,
							  int soulCalRemaining ) {
	// Outcast's !clientNum start veto really does single out slot zero.
	const bool blocked = busy || ( starting && ( academy || slot == 0 ) );
	const bool soulCal = academy && CanRollFromSoulCal( soulCalRemaining );
	return ( saber || ( academy && melee ) ) && ( !blocked || soulCal );
}

constexpr float RollImpactMP( float delta, bool feet, bool waist ) {
	// Crouching first doubles the impact. A successful roll absorbs
	// enough to reduce it below the original standing impact.
	return delta * 2.0f * ( waist ? 0.25f : feet ? 0.5f : 1.0f );
}

struct rollCommandMP_t {
	int	  forward;
	int	  right;
	float speed;
	bool  force;
};

constexpr rollCommandMP_t CmdForRollMP( bool academy, jumpMove_t move, int remaining, float speed ) {
	if ( !InRollMP( move ) || remaining <= 0 ) {
		return { 0, 0, speed, false };
	}
	const bool back = move == jumpMove_t::RollBack;
	// In JK2 the direction assignment is inside the speed gate. JK3
	// applies it in PmoveSingle before testing for a speed override.
	if ( speed > ( academy ? 50 : 200 ) ) {
		if ( academy && remaining <= 800 ) {
			speed = remaining / ( back ? 6.0f : 5.0f );
		} else {
			speed = remaining / ( back ? 2.5f : 1.5f );
		}
		if ( !academy ) {
			speed = static_cast<int>( speed );
		}
		if ( speed > 600.0f ) {
			speed = 600.0f;
		}
	} else if ( !academy ) {
		return { 0, 0, speed, false };
	}
	return { back							   ? -127
			 : move == jumpMove_t::RollForward ? 127
											   : 0,
			 move == jumpMove_t::RollLeft	 ? -127
			 : move == jumpMove_t::RollRight ? 127
											 : 0,
			 speed, true };
}
} // namespace jkx
