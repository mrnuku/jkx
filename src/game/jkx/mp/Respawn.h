// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// The local use-item flag is absent from Q4's wire command. Keep death
// input distinct from selecting a real inventory slot, even on an empty belt.
constexpr int respawnPressMP   = 85;
constexpr int respawnReleaseMP = 86;

constexpr int RespawnDelayMP( bool deathPose ) {
	return deathPose ? 1000 : 1700;
}

// ClientThink_real waits out the death animation before timing out a
// player who would otherwise wait for a powerup to expire.
constexpr bool RespawnRequestedMP( int now, int ready, int seconds, bool powerDuel, bool attack, bool useItem ) {
	if ( now <= ready ) {
		return false;
	}
	const int timeout = powerDuel ? 1 : seconds;
	return attack || useItem || ( timeout > 0 && ( now - ready - 1 ) / 1000 >= timeout );
}
}
