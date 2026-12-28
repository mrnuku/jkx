// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// WP_InitForcePowers preserves the authored NPC pool and interval. A zero
// regeneration override requests WP_ForcePowerRegenerate's ordinary point.
constexpr int ForceMaximumJK3( int maximum ) {
	return maximum > 0 ? maximum : 100;
}

constexpr int ForceRegenIntervalJK3( int rate, bool tired ) {
	return ( rate > 0 ? rate : 100 ) * ( tired ? 2 : 1 );
}

constexpr int ForceRegenBalanceJK3( int energy, int maximum, int amount ) {
	// Force crystals may have already filled the reserve beyond its normal cap.
	if ( energy >= maximum ) {
		return energy;
	}
	const int increment = amount > 0 ? amount : 1;
	return energy >= maximum - increment ? maximum : energy + increment;
}

} // namespace jkx
