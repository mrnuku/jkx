// Copyright (C) 2026 JKX
#pragma once

#include "../sp/vehicle/EmplacedPolicy.h"

namespace jkx {
// The imported Bryar core contains three layers. Each additional charge
// repeats both the powerup beam and the sprite at its head.
constexpr int BryarFlightLayers( int charge ) {
	return 3 + 2 * ( charge <= 1 ? 0 : charge >= 5 ? 4 : charge - 1 );
}

// Raven's FX_BryarProjectileThink and FX_BlasterProjectileThink use the
// snapshot trajectory when velocity disappears. Q4 keeps the launch or
// reflection heading on the projectile's forward axis.
inline idVec3 BoltFlightDirection( idVec3 forward, const idVec3 &trajectory, bool arena = false ) {
	// Arena callbacks only receive trDelta, never a second heading.
	if ( !arena && !forward.LengthSqr( ) ) {
		forward = trajectory;
	}
	if ( !forward.LengthSqr( ) ) {
		forward.z = 1.0f;
	}
	forward.Normalize( );
	return forward;
}

// Campaign blasters shorten the tail after firing or bouncing to reduce
// clipping. Arena callbacks always submit a unit vector, including previews.
constexpr float BoltTailScale( bool arena, bool blaster, int age, int tailMsec ) {
	if ( arena ) {
		return 1.0f;
	}
	if ( blaster || tailMsec > 0 ) {
		return MountedTailScale( age, tailMsec > 0 ? tailMsec : 75 );
	}
	const float scale = age / 75.0f;
	return scale < 0.05f ? 0.05f : scale > 1.0f ? 1.0f : scale;
}
} // namespace jkx
