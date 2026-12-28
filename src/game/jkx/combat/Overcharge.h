// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {

// ClientTimerActions runs on the player's clock, even while both pools
// are below the cap. A pickup never restarts the one-second interval.
constexpr int ElapsedPulses( int previous, int now, int spawn ) {
	if ( now <= spawn || now <= previous ) {
		return 0;
	}
	return ( now - spawn ) / 1000 - ( previous > spawn ? ( previous - spawn ) / 1000 : 0 );
}

constexpr int DecayExcess( int points, int maximum, int pulses ) {
	if ( points <= maximum ) {
		return points;
	}
	return points - maximum > pulses ? points - pulses : maximum;
}

constexpr bool MultiplayerDecay( gameVariant_t variant ) {
	return variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP;
}

} // namespace jkx
