// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr bool JediWallSurfaceSP( bool academy, float normalZ ) {
	return normalZ >= 0.0f && normalZ <= ( academy ? 0.4f : 0.0f );
}

// A wall immediately across the path ends an Academy run. Glancing contact
// still permits the runner to slide around the obstruction.
constexpr bool JediWallBlockedJK3( float fraction, float dot ) {
	return fraction < 1.0f && dot <= -0.999f;
}

} // namespace jkx
