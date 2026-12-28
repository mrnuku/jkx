// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// An old marker handle alone cannot distinguish a removed and respawned
// waypoint. Both the tracked goal and its last known marker must survive.
constexpr bool MayUseLastWaypointJK3( int goal, int tracked, int node, int savedNode, bool hasCurrent ) {
	return !hasCurrent && goal && goal == tracked && node && node == savedNode;
}

enum class directRoute_t {
	PATH,
	DIRECT,
	NODE,
	PROBE
};

// STEER::SafeToGoTo checks a short walk before the graph. The trace
// succeeds for subsequent calls only, even when it is clear this frame.
constexpr directRoute_t DirectRouteJK3( float distance, float height, bool neighbors, bool cached, bool probeReady ) {
	if ( distance < 110 && height > -50 && height < 50 ) {
		return directRoute_t::DIRECT;
	}
	if ( distance < 500 && neighbors ) {
		return directRoute_t::NODE;
	}
	if ( distance < 400 ) {
		if ( cached ) {
			return directRoute_t::DIRECT;
		}
		if ( probeReady ) {
			return directRoute_t::PROBE;
		}
	}
	return directRoute_t::PATH;
}

constexpr bool NeighborEdgeJK3( float distance, bool jump, bool flying ) {
	return !jump && !flying && distance < 400;
}

constexpr int AvoidSideJK3( int side, int deadline, int now, float alignment ) {
	if ( !side || deadline < now ) {
		return alignment < 0 ? -1 : 1;
	}
	return side;
}
} // namespace jkx
