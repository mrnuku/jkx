// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// G_CheckClientIdle resets the observation window on a view change or
// a protected channel. Neither alone breaks an already playing variation.
constexpr bool IdleResetJK3MP( bool interrupt, bool standing, bool held, float viewChange ) {
	return interrupt || !standing || held || viewChange > 10.0f;
}

struct idlePoseJK3MP_t {
	int life   = 0;
	int number = 0;
	int start  = -1;

	// Spawn ids protect the slot. The reliable start or interruption must
	// also belong to this life, even when it arrives before the snapshot.
	constexpr void Queue( int currentLife, int eventLife, int pose, int time ) {
		if ( eventLife >= currentLife && eventLife >= life && pose >= 0 && pose <= 4 &&
			 ( eventLife > life || time > start ) ) {
			life   = eventLife;
			number = pose;
			start  = time;
		}
	}

	constexpr void Initial( int currentLife, int eventLife, int pose, int time, int originalStart ) {
		if ( pose > 0 && originalStart >= 0 && originalStart <= time ) {
			Queue( currentLife, eventLife, pose, originalStart );
		}
	}

	constexpr bool Active( int currentLife, int now, int duration ) const {
		return life == currentLife && number && now >= start && now - start < duration;
	}
};
} // namespace jkx
