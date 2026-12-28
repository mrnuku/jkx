// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr int	SPOTLIGHT_INTERVAL = 50;
constexpr float SPOTLIGHT_RANGE	   = 2048.0f;

constexpr bool SpotlightDetects( float fraction, float distanceSquared ) {
	// Raven checks the player's distance to the solid impact, not the
	// distance to the ray or whether a character blocks it.
	return fraction < 1.0f && distanceSquared < 140.0f * 140.0f;
}

constexpr float SpotlightLightDistance( float radius ) {
	// CG_General draws the light just short of the surface.
	return radius - 5.0f;
}

constexpr float SpotlightBlend( int elapsed ) {
	return elapsed <= 0 ? 0.0f : elapsed >= SPOTLIGHT_INTERVAL ? 1.0f : float( elapsed ) / SPOTLIGHT_INTERVAL;
}

} // namespace jkx
