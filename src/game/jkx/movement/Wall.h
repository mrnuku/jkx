#pragma once

namespace jkx {
constexpr float WallRunSpeed( int forward ) {
	return forward < 0 ? 100.0f : forward > 0 ? 250.0f : 175.0f;
}

constexpr bool WallRunSurfaceJK3( float normalZ ) {
	return normalZ >= 0.0f && normalZ <= 0.4f;
}

constexpr bool WallRunBlockedJK3( float fraction, float dot ) {
	// Only a head-on obstruction stops the run. Let glancing turns continue.
	return fraction < 1.0f && dot <= -0.999f;
}
} // namespace jkx
