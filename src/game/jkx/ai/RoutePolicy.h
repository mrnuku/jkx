// Copyright (C) 2026 JKX
#pragma once

#include "Steering.h"

namespace jkx {
constexpr bool WithinNodeRadius( float distanceSquared, float height, float radius ) {
	return height > -18.0f && height < 18.0f && distanceSquared < radius * radius;
}

constexpr bool RouteNearEnd( float fraction, float distance, float radius, float height, bool saber ) {
	return CheckAhead( fraction, height, distance, radius, false, saber );
}

constexpr bool LargeRouteHullJK3( float radius, float height ) {
	return radius > 20.0f || height > 60.0f;
}

constexpr float EdgeDangerJK3( float distance, float radius ) {
	if ( radius <= 0.0f || distance >= radius ) {
		return 0.0f;
	}
	const float danger = ( radius - distance ) / radius;
	return danger * danger;
}

// NAV::DecayDangerSenses runs at Raven's 20 Hz. Use elapsed simulation
// ticks rather than the number of Q4 render frames or path queries.
constexpr float DecayDangerJK3( float danger, int elapsed ) {
	const float loss = elapsed > 0 ? ( elapsed / 50 ) * ( 50.0f / 10000.0f ) : 0.0f;
	return danger > loss ? danger - loss : 0.0f;
}

constexpr float RouteCostJK3( float distance, bool waypoint, float danger ) {
	return distance + 8000.0f * danger + ( waypoint ? 0.0f : 500.0f );
}

constexpr float RegionBiasJK3( int region, int previousRegion, int goalRegion ) {
	return ( previousRegion >= 0 && region != previousRegion ? 100.0f * 100.0f : 0.0f ) +
		   ( goalRegion >= 0 && region != goalRegion ? 300.0f * 300.0f : 0.0f );
}

constexpr bool InsideEdgeJK3( float projection ) {
	return projection > 0.0f && projection < 1.0f;
}
}
