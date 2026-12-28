// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Raven marks both directions of an edge as flying when either endpoint
// floats. A targetJump on that link adds a second independent restriction.
constexpr bool WaypointEdgeAllowedJK3( bool fromAir, bool toAir, bool jump, bool canFly, bool canJump ) {
	return ( !( fromAir || toAir ) || canFly ) && ( !jump || canJump );
}

constexpr bool KeepWaypointJetJK3( bool grounded, float groundFraction ) {
	return !grounded && groundFraction > 0.9f;
}

constexpr bool AutoConnectJK3( float heightDelta, float distance, bool nonWaypoint, int &nonWaypointCount ) {
	if ( heightDelta < -60.0f || heightDelta > 60.0f || distance > 500.0f ) {
		return false;
	}
	if ( nonWaypoint ) {
		// Academy counts the first nearby goal or combat point before testing
		// its shorter reach. Even a rejected one can consume the single slot.
		++nonWaypointCount;
		if ( nonWaypointCount > 1 || distance > 250.0f ) {
			return false;
		}
	}
	return true;
}

constexpr float NodeDistanceJK3( float distanceSquared, float heightDelta, bool island, bool previousUnlinked ) {
	// GetNearestNode compares against the integer quotient of VIEW_RANGE / 4.
	constexpr int viewRange = 550;
	const float	  height	= heightDelta < 0.0f ? -heightDelta : heightDelta;
	if ( height > viewRange / 4 ) {
		return -1.0f;
	}
	if ( height > 30.0f ) {
		distanceSquared += height * height;
	}
	// Only the height penalty affects eligibility. The graph biases affect ordering.
	if ( distanceSquared > viewRange * viewRange ) {
		return -1.0f;
	}
	if ( island ) {
		distanceSquared *= 3.0f;
	}
	if ( previousUnlinked ) {
		distanceSquared += 200.0f * 200.0f;
	}
	return distanceSquared;
}

// Keep map entities distinct from Outcast's zero-based waypoint node IDs.
constexpr int WAYPOINT_ENTITY_LIMIT_JK3 = ( 1 << 12 ) - 3;
constexpr int WAYPOINT_HANDLE_BASE_JK3	= 0x40000000;

constexpr int WaypointHandleJK3( int entityNumber ) {
	return entityNumber >= 0 && entityNumber < WAYPOINT_ENTITY_LIMIT_JK3 ? WAYPOINT_HANDLE_BASE_JK3 + entityNumber : -1;
}

constexpr int WaypointEntityJK3( int handle ) {
	return handle >= WAYPOINT_HANDLE_BASE_JK3 && handle < WAYPOINT_HANDLE_BASE_JK3 + WAYPOINT_ENTITY_LIMIT_JK3
			   ? handle - WAYPOINT_HANDLE_BASE_JK3
			   : -1;
}
} // namespace jkx
