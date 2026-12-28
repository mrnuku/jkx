// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Raven's emitter trail predicts with velocity in both terms. Academy
// dropped the quadratic term only for the particle's actual position.
constexpr float BeamOffset( int elapsed, bool quadratic ) {
	const float seconds = elapsed * 0.001f;
	return seconds * 3000.0f + ( quadratic ? seconds * seconds * 0.5f * 3000.0f : 0.0f );
}

// Both the beam_lights runner and each of its two electricity primitives
// round an independent authored count in the range [0, 0.6].
constexpr bool BeamChild( float draw ) {
	return draw * 0.6f >= 0.5f;
}
}
