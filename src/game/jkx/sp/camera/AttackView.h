// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// G_CheckClampUcmd uses animation length and the remaining hold, even
// when they belong to different channels. Do not normalize against the
// weapon cooldown or advance the animator when sampling a second view.
struct attackClockSP_t {
	int length;
	int remaining;

	constexpr float Progress( ) const {
		return length > 0 ? float( length - remaining ) / length : 0.0f;
	}

	constexpr float PullBack( ) const {
		if ( length <= 0 ) {
			return 0.0f;
		}
		const int elapsed = length - remaining;
		return float( elapsed < remaining ? elapsed : remaining ) / length * 120.0f;
	}

	// Saber protection backs off and looks down for the sustained spin.
	constexpr float Protect( ) const {
		const int elapsed = length - remaining;
		return elapsed <= 300 ? elapsed / 300.0f * 90.0f : remaining <= 300 ? remaining / 300.0f * 90.0f : 90.0f;
	}
};

constexpr bool CircleGrappleJK3SP( int slowDeath ) {
	// A matrix effect takes over at higher settings.
	return slowDeath <= 3;
}
} // namespace jkx
