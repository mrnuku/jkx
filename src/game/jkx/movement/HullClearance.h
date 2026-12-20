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

constexpr float NavigationTagHeight( float z ) {
	return z + 0.125f;
}
} // namespace jkx
