// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Raven misc_model_throw_at_target4. Gravity changes both the horizontal
// coefficient and the minimum upward speed after adding the impulse.
constexpr float ThrowKnockbackJK3( float distance ) {
	return distance > 100.0f ? 100.0f : 200.0f - distance;
}

constexpr float ThrowHorizontalJK3( float knockback, float scale, float mass, bool gravity ) {
	return scale * knockback / ( mass < 50.0f ? 50.0f : mass ) * ( gravity ? 0.8f : 1.0f );
}

constexpr float ThrowVerticalJK3( float speed, float direction, float knockback, float scale, float mass ) {
	const float vertical = speed + direction * scale * knockback / ( mass < 50.0f ? 50.0f : mass ) * 1.5f;
	return vertical < knockback ? knockback : vertical;
}
}
