// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {
// CanDamage tests world-space XY offsets around the bounds midpoint.
// The four offset checks in MP deliberately require a clear trace, even
// when the first obstacle on an offset trace is the target itself.
struct blastProbe_t {
	int x;
	int y;
};

constexpr blastProbe_t blastProbes[] = { { 0, 0 }, { 15, 15 }, { 15, -15 }, { -15, 15 }, { -15, -15 } };

constexpr bool BlastExposure( gameVariant_t variant, bool midpoint, bool solid, bool brushModel, bool clear,
							  bool hitTarget ) {
	switch ( variant ) {
		case gameVariant_t::JK2SP:
			return hitTarget || ( clear && !solid );
		case gameVariant_t::JK3SP:
			return hitTarget || ( clear && !( solid && brushModel ) );
		case gameVariant_t::JK2MP:
		case gameVariant_t::JK3MP:
			return clear || ( midpoint && hitTarget );
		default:
			return false;
	}
}

constexpr float BlastFalloff( float damage, float radius, float distance ) {
	if ( radius < 1 ) {
		radius = 1;
	}
	return distance >= radius ? 0.0f : float( damage * ( 1.0 - distance / radius ) );
}

// Only the component of motion directly away from the blast protects
// a fast Academy vehicle and its rider.
constexpr float VehicleBlastDamageJK3( float points, float speed, float similarity ) {
	return speed > 300.0f && similarity > 0.0f ? points * ( 1.0f - similarity ) : points;
}
} // namespace jkx
