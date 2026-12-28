// Copyright (C) 2026 JKX
#pragma once

#include "../../movement/Trajectory.h"

namespace jkx {
template<class T> constexpr T ThermalPositionSP( const T &base, const T &delta, const T &gravity, float seconds ) {
	return base + delta * seconds + GravityOffset( gravity, seconds );
}

constexpr int ThermalHitTimeSP( int previous, int now, float fraction ) {
	return previous + static_cast<int>( ( now - previous ) * fraction );
}

constexpr bool ThermalRollSP( float normalZ, float reboundZ ) {
	return normalZ > 0.7f && reboundZ < 40.0f;
}

// G_GroundTrace keeps steep slopes as clip planes. Only a clear probe
// or an upward launch away from the support releases the grenade.
constexpr bool ThermalSupportSP( float fraction, float velocityZ, float outward ) {
	return fraction < 1.0f && !( velocityZ > 0.0f && outward > 10.0f );
}

constexpr int ThermalLeadSP( int frame, float fraction ) {
	return BounceLeadSP( frame, fraction );
}

constexpr float ThermalOverbounceSP( bool actor ) {
	return actor ? 1.001f : 1.5f;
}

constexpr float ThermalRollDampingSP( bool support ) {
	return support ? 0.9f : 0.975f;
}
} // namespace jkx
