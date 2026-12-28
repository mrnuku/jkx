// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr bool TrickActiveMP( int until, int now ) {
	return until != 0 && until >= now;
}

enum class trickAim_t {
	Players,
	Gesture,
	NPC,
	Diversion
};

// Academy tests the same short trace even for the area powers. A wall
// consumes the gesture, but only a distant distraction spends Force.
constexpr trickAim_t TrickAimMP( bool academy, int rank, bool nonClient, bool startSolid, float fraction,
								 bool noForce = false ) {
	if ( !academy || !nonClient || noForce || startSolid || fraction >= 1.0f ) {
		return trickAim_t::Players;
	}
	// ForceTelepathyCheckDirectNPCTarget retains the old 2048-unit scale
	// even though the actual ray only spans 256 units.
	return rank > 1 && fraction * 2048 > 64 ? trickAim_t::Diversion : trickAim_t::Gesture;
}

struct trickFade_t {
	int time  = 0;
	int alpha = 255;

	constexpr bool Update( int now, bool tricked ) {
		// CG_Player discards the old fade when the slot may have changed.
		const int previous = time;
		const int elapsed  = now - previous;
		time			   = now;
		if ( !previous || elapsed < 0 || elapsed > 1000 ) {
			alpha = 255;
			return false;
		}
		if ( tricked ) {
			if ( alpha <= 1 ) {
				alpha = 1;
				return true;
			}
			alpha = static_cast<int>( alpha - elapsed * 0.5f );
			if ( alpha < 0 ) {
				alpha = 0;
			}
		} else {
			alpha += elapsed;
			if ( alpha > 255 ) {
				alpha = 255;
			}
		}
		return false;
	}
};
}
