// Copyright (C) 2026 JKX
#pragma once

#include "../../jk3/vehicle/Movement.h"

namespace jkx {
// Academy campaign stores ps.speed as an integer. Retain the fraction
// in this command's acceleration and discard it at the playerState write.
constexpr int WalkerSpeedJK3SP( float speed, int forward, float increment, float decel, float idle, float minimum,
								float maximum, bool walking ) {
	const float cap = walking ? maximum * 0.275f : maximum;
	return int( VehicleSpeedJK3( int( speed ), forward, increment, decel, idle, minimum, cap ) );
}

// Only NPCs turn by steering input. Raven doubles their turn authority,
// with an extra allowance at high speed, before applying the frame scale.
constexpr float WalkerTurnJK3SP( float speed, bool turnWhenStopped, float turning, float timeModifier, int right ) {
	if ( !right || ( !speed && !turnWhenStopped ) ) {
		return 0.0f;
	}
	float turn = turning * 2.0f;
	if ( speed > 200.0f ) {
		turn += turn * speed / 200.0f * 0.05f;
	}
	return ( right < 0 ? turn : -turn ) * timeModifier;
}
} // namespace jkx
