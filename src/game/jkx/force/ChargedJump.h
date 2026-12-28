// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// WP_GetVelocityForForceJump writes both pushes relative to the original
// velocity. The second write discards forward thrust, but forward input
// still halves the lateral push and takes priority for animation.
constexpr float ChargedJumpRight( int forward, int right ) {
	const float speed = forward ? 50.0f : 100.0f;
	return right > 0 ? speed : right < 0 ? -speed : 0.0f;
}

constexpr bool ChargedJumpReadySP( int rank, bool grounded, bool locked, int health ) {
	return rank > 0 && grounded && !locked && health > 0;
}
}
