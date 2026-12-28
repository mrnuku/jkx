// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Jedi_CombatDistance and the pain path in Jedi_Attack use different
// hand tolerances during the last 200 ms of Kyle's grab.
constexpr bool KyleGrabRange( float distanceSquared, float height, float handDistance, bool inPain = false ) {
	return height >= -8 && height <= 8 && distanceSquared <= 10000 &&
		   ( inPain ? handDistance < 88.0f : handDistance <= 72.0f );
}

constexpr bool HowlerDamageRange( float distanceSquared, float radius ) {
	return distanceSquared < radius * radius * 0.25f;
}

constexpr float HowlerShake( float tongueDistance ) {
	// Raven's intensity increases with distance right up to the cutoff.
	return tongueDistance < 256.0f ? tongueDistance / 128.0f : 0.0f;
}

} // namespace jkx
