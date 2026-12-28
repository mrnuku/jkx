// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr float normalJumpVelocity	 = 225.0f;
constexpr float forceJumpHeights[]	 = { 32.0f, 96.0f, 192.0f, 384.0f };
constexpr float forceJumpStrengths[] = { 0.0f, 420.0f, 590.0f, 840.0f };

// Raven PM_CheckJump scales the extra impulse down toward ordinary jump
// velocity as the actor approaches the height limit. The caller has
// already accepted rank 1 through 3 and owns depletion, release and coasting.
constexpr float ForceAscentSpeed( int rank, float height ) {
	const float cap = forceJumpHeights[ rank ];
	return ( cap - height ) / cap * forceJumpStrengths[ rank ] / 10.0f + normalJumpVelocity;
}
} // namespace jkx
