// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// WP_SaberThrow gives even a tapped throw a full second of flight.
constexpr bool RecallFlyingSaberSP( int rank, int age, bool held, bool atRange, bool exhausted ) {
	return ( !held && age > 1000 ) || ( rank < 3 && age > 3000 ) || ( rank == 1 && atRange ) ||
		   ( rank == 3 && exhausted );
}

constexpr bool RecoverDroppedSaberSP( int now, int settled, bool player ) {
	return settled >= 0 && now - settled > ( player ? 15000 : 5000 );
}

constexpr bool ThrowableProfileJK3SP( bool throwable, bool single, int blades, int mask, bool dual ) {
	return throwable || ( single && blades > 1 && mask == 1 && !dual );
}

constexpr int FlightMaskJK3SP( int blades, bool single, bool catching, int mask ) {
	return single && ( !catching || mask ) ? 1 : ( 1 << ( blades < 1 ? 1 : blades > 8 ? 8 : blades ) ) - 1;
}

// Academy seeds with the last homing target, Outcast with the wielder's
// enemy. Only a seed may start the search with a negative rating.
constexpr bool RateFlightTargetSP( bool academy, int slot, float rating, float best ) {
	return slot == ( academy ? -2 : -1 ) || rating > best;
}

constexpr bool BreakFlightBrushSP( bool academy, int flags, bool allowed ) {
	return !academy || ( !( flags & 1 ) && ( ( flags & 16 ) || !( flags & 32 ) ) && allowed );
}

} // namespace jkx
