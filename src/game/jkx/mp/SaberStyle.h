#pragma once

namespace jkx {
constexpr int saberAttackCycleImpulse = 59;

// WP_InitForcePowers validates the saved preference before ClientSpawn applies the offense ceiling.
constexpr int SpawnSaberStyleJK3MP( int saberLevel, int offense ) {
	const int preferred = saberLevel >= 1 && saberLevel <= 3 ? saberLevel : 1;
	return offense <= 0 ? 1 : offense < preferred ? offense : preferred;
}

// Single-saber branch of both MP titles, Cmd_SaberAttackCycle_f and WP_SaberPositionUpdate.
struct saberStyle_t {
	int saberAnimLevel	= 2;
	int saberCycleQueue = 0;

	int DrawLevel( ) const {
		return saberCycleQueue ? saberCycleQueue : saberAnimLevel;
	}

	void Update( bool busy ) {
		if ( saberCycleQueue && !busy ) {
			saberAnimLevel	= saberCycleQueue;
			saberCycleQueue = 0;
		}
	}

	void Cycle( int offense, bool busy ) {
		if ( offense < 1 ) {
			return;
		}
		const int next	= DrawLevel( ) + 1;
		saberCycleQueue = next > offense ? 1 : next;
		Update( busy );
	}
};
}
