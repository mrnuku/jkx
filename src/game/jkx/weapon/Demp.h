// Copyright (C) 2026 JKX
#pragma once

#include "Terminal.h"

class idProjectile;

namespace jkx {
// A tap still emits the smallest MP shell. Only its damage is reduced.
constexpr bool DempTapMP( int held ) {
	return held < 700;
}

constexpr int DempDamageMP( int charge, bool tap ) {
	return tap ? 1 : charge == 1 ? 8 : charge == 2 ? 12 : 19;
}

constexpr bool DempArena( gameVariant_t variant ) {
	return variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP;
}

constexpr bool DempOwner( gameVariant_t variant, bool player, bool shooter ) {
	// Academy also admits a map shooter's temporary client.
	return !DempArena( variant ) || player || ( variant == gameVariant_t::JK3MP && shooter );
}

constexpr float DempRadius( gameVariant_t variant, int elapsed, int charge ) {
	const int duration = DempShellDuration( variant );
	if ( duration == 0 || elapsed <= 0 ) {
		return 0.0f;
	}
	// Both games process the last pulse even if the think ran late.
	const float fraction = float( elapsed ) / duration;
	const float factor	 = DempArena( variant ) && charge > 1 ? float( charge * 0.6 ) : 1.0f;
	return ( fraction * ( fraction * fraction ) ) * 200.0f * factor;
}

constexpr bool DempPulseHit( gameVariant_t variant, int charge, bool self, float distance, float lastRadius,
							 float radius ) {
	// MP deliberately overlaps the previous band and stores its radius in
	// an integer. SP sweeps a continuous shell that can hit its owner.
	if ( DempArena( variant ) ) {
		return !self && distance < radius && distance + 16 * charge >= int( lastRadius );
	}
	return distance < radius && distance >= lastRadius;
}

void DempDetonateMP( idProjectile &projectile, int charge, bool tap );
}
