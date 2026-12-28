// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// G_CheckForLedge returns zero for *any* floor hit in the 256-unit
// probe, even one deep enough to pass the subsequent 128-unit test.
constexpr int LedgeFallLevel( float fraction, float drop ) {
	if ( fraction < 1.0f ) {
		return 0;
	}
	const int distance = static_cast<int>( drop );
	return distance >= 256 ? 2 : distance >= 128 ? 1 : 0;
}

constexpr float LedgeThrowSpeed( float knockback, float physicsBounce, bool gravity ) {
	const float speed = knockback * 85.0f / ( physicsBounce > 0.0f ? physicsBounce : 200.0f );
	return gravity ? speed * 0.8f : speed;
}
}
