// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Hiding spots protect against distant observers only. Directional hiding
// compares the target-to-observer vector, not the observer's facing.
constexpr bool HiddenFromSearchSP( float radius, float distanceSquared, bool directional, float dot ) {
	return radius > 0 && distanceSquared > radius * radius && ( !directional || dot > 0.5f );
}

constexpr bool SearchForReplacement( bool saber, float distanceSquared, float range ) {
	return !saber && distanceSquared > range * range;
}

constexpr bool SearchLastWaypointSP( bool hunting, bool pursuing, int waypoint ) {
	return hunting && pursuing && waypoint >= 0;
}

constexpr bool ClearOnFailedSearchSP( bool academy, bool ignoreEnemies ) {
	return academy || ignoreEnemies;
}

}
