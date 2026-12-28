// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr int LOB_ATTEMPTS = 7;

// Both releases use crandom for the aim-stat error, so the positive
// endpoint is inclusive unlike the separate five-unit Q_flrand jitter.
constexpr float LobAimError( int draw, int aim ) {
	return 2.0f * ( draw / 32767.0f - 0.5f ) * ( 6 - aim ) * 2.0f;
}

// WP_LobFire never clamps the search to its nominal min/max parameters.
// After the ideal arc the first retry is 200, skipping the ideal speed.
constexpr float LobSpeed( int attempt, float ideal = 300.0f ) {
	const float first = ideal == 0.0f ? 300.0f : ideal < 100.0f ? 100.0f : ideal;
	const int	skip  = static_cast<int>( ( first - 100.0f ) / 100.0f );
	return attempt == 0 ? first : first + ( attempt - skip + ( attempt >= skip ? 1 : 0 ) ) * 100.0f;
}

constexpr int LobNextSample( int elapsed, int duration ) {
	return elapsed + 500 < duration ? elapsed + 500 : duration;
}

constexpr bool LobAccepted( bool enemy, float normalZ, float missSquared ) {
	return enemy || ( normalZ > 0.7f && missSquared < 4096.0f );
}

struct lobFallback_t {
	float nearest = 16777216.0f; // Q3_INFINITE

	// A breakable may replace the fallback without changing the distance
	// that another blocked arc must beat. Ties keep the earlier arc.
	constexpr bool Replace( float missSquared, bool damageable, bool sameTeam ) {
		if ( missSquared < nearest ) {
			nearest = missSquared;
			return true;
		}
		return damageable && !sameTeam;
	}
};
} // namespace jkx
