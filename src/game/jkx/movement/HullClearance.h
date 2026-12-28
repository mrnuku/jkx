// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {
enum class hullClearance_t {
	Clear,
	Blocked,
	Raise
};

constexpr hullClearance_t HullClearance( bool startSolid, float fraction, bool fix ) {
	if ( startSolid ) {
		return hullClearance_t::Blocked;
	}
	if ( fraction >= 1.0f ) {
		return hullClearance_t::Clear;
	}
	return fix ? hullClearance_t::Raise : hullClearance_t::Blocked;
}

constexpr bool CheckSpawnFloor( bool combat, bool checkFloor, int flags ) {
	// SFB_NOTSOLID removes bodies from the trace, while SFB_STARTINSOLID
	// alone exempts a spawn from the placement check.
	return ( combat || checkFloor ) && !( flags & 128 );
}

constexpr int InvestigationMask( int clip, int body, int botClip ) {
	return ( clip & ~body ) | botClip;
}

enum class investigationHull_t {
	Blocked,
	TooHigh,
	Reachable
};

constexpr float ExpandDistance( float minimum, float maximum, float fraction ) {
	return maximum - minimum * fraction;
}

constexpr bool NavigationMarker( gameVariant_t variant, int width, bool combat ) {
	if ( variant == gameVariant_t::NONE || variant == gameVariant_t::JK2MP ) {
		return false;
	}
	// The narrower waypoint_navgoal classes disappeared from Academy SP.
	return combat || width == 16 ||
		   ( variant != gameVariant_t::JK3SP && ( width == 8 || width == 4 || width == 2 || width == 1 ) );
}

constexpr float WaypointHalfWidth( gameVariant_t variant, bool smallPoint ) {
	return smallPoint ? 2.0f : variant == gameVariant_t::JK3MP ? 15.0f : 16.0f;
}

constexpr float WaypointStartHeight( gameVariant_t variant, bool smallPoint, int flags, float height ) {
	return variant == gameVariant_t::JK3SP && !smallPoint && ( flags & 2 ) ? height + 128.0f : height;
}

constexpr float WaypointDistance( gameVariant_t variant, float minimum, float fraction ) {
	// Outcast and Academy MP truncate after each probe, before passing the
	// shorter trace length to the next direction. Academy SP keeps floats.
	return variant == gameVariant_t::JK3SP ? minimum * fraction : float( int( minimum * fraction ) );
}

constexpr float WaypointRadius( gameVariant_t variant, bool smallPoint, float distance ) {
	return smallPoint ? 2.0f : variant == gameVariant_t::JK3SP ? distance + 16.0f : distance;
}

constexpr int NavigationGoalRadius( int width, float radius ) {
	return width == 16 ? ( radius != 0.0f ? int( radius ) : 12 ) : width;
}

constexpr bool NavigationGoalDistance( gameVariant_t variant, float distanceSquared, int radius ) {
	const float square = float( radius ) * radius;
	return variant == gameVariant_t::JK3SP ? distanceSquared < square : distanceSquared <= square;
}

constexpr float NavigationTagHeight( float z ) {
	return z + 0.125f;
}

// SP_point_combat raises currentOrigin. SP_waypoint_navgoal raises
// only the script tag, leaving the navigation node at its authored Z.
constexpr float NavigationNodeHeightJK3( float z, bool combat ) {
	return combat ? NavigationTagHeight( z ) : z;
}
} // namespace jkx
