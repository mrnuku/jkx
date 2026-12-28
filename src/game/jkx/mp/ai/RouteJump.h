// Copyright (C) 2026 JKX
#pragma once

#include "../ChargedJump.h"

namespace jkx {
constexpr bool BotChargeAvailableMP( int rank, float charge ) {
	// WPConstantRoutine uses the normal jump velocity at level zero.
	const float strength = rank ? ChargeLimitMP( rank ) : 225.0f;
	return charge < strength - 100.0f;
}

constexpr bool BotShorterRouteMP( float best, float remaining, int rank, int required ) {
	// Both releases compare the -1 sentinel as a distance. In particular
	// a blocked best route lets the next affordable neighbor replace it.
	return rank >= required && ( remaining < best - 64.0f || best == -1.0f );
}

constexpr bool AuthoredTrailLengthMP( float distance, bool sameLink, bool sameStart, bool sameEnd ) {
	return distance >= 0.0f && sameLink && sameStart && sameEnd;
}
}
