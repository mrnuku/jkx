// Copyright (C) 2026 JKX
#pragma once

// A ranged fog material opts in to a linear ramp. Both globals are per view,
// so rendering a portal or a second local view cannot latch the last zoom.
namespace openq4 {
constexpr int FOG_RANGE_PARM = 8;
constexpr int FOG_END_PARM	 = 9;

struct fogRamp_t {
	float start;
	float end;

	constexpr bool Active( ) const {
		return end > start && start >= 0.0f;
	}

	// The fragment path adds 0.5 to S. Map the interval onto texel
	// centres 0 and 255 so clamped samples at either end are exact.
	constexpr float Scale( ) const {
		return -( 255.0f / 256.0f ) / ( end - start );
	}

	constexpr float Bias( ) const {
		return start * Scale( ) + 0.5f / 256.0f - 0.5f;
	}
};

constexpr fogRamp_t FogRamp( float depth, float range, float cutoff ) {
	if ( range < 0.0f ) {
		// Academy campaign designers supply a start relative to the
		// original depth. The arena renderer instead uses the map cutoff.
		if ( !cutoff ) {
			return { -range >= depth ? depth - 1.0f : -range, depth };
		}
		return { -range, cutoff };
	}
	if ( range > 0.0f ) {
		// RB_StageIteratorGeneric only applies its 16-unit minimum when
		// zoom would otherwise leave less than the requested linear span.
		const float start = cutoff - range;
		return { cutoff - depth < range ? ( start < 16.0f ? 16.0f : start ) : depth, cutoff };
	}
	return { };
}
}
