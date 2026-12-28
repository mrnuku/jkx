// Copyright (C) 2026 JKX
#pragma once

#include "../../GameVariant.h"

namespace jkx {
enum class waypointRecovery_t {
	NONE,
	GOAL,
	PREVIOUS,
	TELEPORT
};

// STEER::DeActivate only falls back to the last node when the current
// node is too far away. The unseen relocation is a last resort.
constexpr waypointRecovery_t WaypointRecoveryJK3( int elapsed, bool current, float distanceSquared, bool previous,
												  bool hidden, bool solid ) {
	if ( elapsed <= 2000 ) {
		return waypointRecovery_t::NONE;
	}
	if ( elapsed <= 8000 || !previous || ( current && distanceSquared <= 150.0f * 150.0f ) ) {
		return waypointRecovery_t::GOAL;
	}
	return elapsed > 15000 && hidden && !solid ? waypointRecovery_t::TELEPORT : waypointRecovery_t::PREVIOUS;
}

// Clear the current node and path cursor without discarding the assigned
// destination. A vertical move alone can leave stale AAS nodes in use.
constexpr bool InvalidateRouteAfterRelocation( gameVariant_t variant, int &currentArea, int &pathArea, int &pathLength,
											   int &pathTime ) {
	if ( variant != gameVariant_t::JK3SP ) {
		return false;
	}
	currentArea = 0;
	pathArea	= 0;
	pathLength	= 0;
	pathTime	= 0;
	return true;
}
} // namespace jkx
