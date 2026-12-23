#pragma once
#include "../GameVariant.h"

namespace jkx {
constexpr int saberAttackCycleImpulse = 59;

// WP_InitForcePowers validates the saved preference before ClientSpawn applies the offense ceiling.
constexpr int SpawnSaberStyle( int saberLevel, int offense ) {
	const int preferred = saberLevel >= 1 && saberLevel <= 3 ? saberLevel : 1;
	return offense <= 0 ? 1 : offense < preferred ? offense : preferred;
}

// Single-saber branch of both MP titles, Cmd_SaberAttackCycle_f and WP_SaberPositionUpdate.
struct saberStyle_t {
	int saberAnimLevel	= 2;
	int saberCycleQueue = 0;

	constexpr int DrawLevel( ) const {
		return saberCycleQueue ? saberCycleQueue : saberAnimLevel;
	}

	constexpr void Update( bool busy ) {
		if ( saberCycleQueue && !busy ) {
			saberAnimLevel	= saberCycleQueue;
			saberCycleQueue = 0;
		}
	}

	// WP_SaberPositionUpdate honors a busy player's choice even if the
	// attack ends in death. Follow views and intermissions skip that update.
	constexpr void UpdateAfterDeath( bool spectating, bool intermission ) {
		if ( !spectating && !intermission ) {
			Update( false );
		}
	}

	constexpr void Select( int level, bool busy ) {
		saberCycleQueue = level;
		Update( busy );
	}

	constexpr int Next( int offense ) const {
		const int next = DrawLevel( ) + 1;
		return next > offense ? 1 : next;
	}

	constexpr void Cycle( int offense, bool busy ) {
		Select( Next( offense ), busy );
	}
};

// Raven G_InitWorldSession discards preferences when the rules change. Latch
// the current rules at spawn since rescanSI may already describe the next map.
struct saberSession_t {
	int			  serverRun	 = 0;
	gameVariant_t variant	 = gameVariant_t::NONE;
	int			  gameType	 = 0;
	bool		  special	 = false;
	int			  saberLevel = 0;

	constexpr bool Matches( int run, gameVariant_t title, int mode, bool alternate ) const {
		return serverRun == run && variant == title && gameType == mode && special == alternate;
	}

	constexpr int Begin( int run, gameVariant_t title, int mode, bool alternate, int previous ) {
		const bool same	 = Matches( run, title, mode, alternate );
		const int  level = previous ? previous : saberLevel;
		*this			 = { run, title, mode, alternate, 0 };
		return same ? level : 0;
	}
};

// ClientSpawn retains the Force data that owns the committed stance.
// The pending cycle belongs to the old life and must not follow it.
constexpr saberStyle_t SpawnSaberStyleJK2MP( int previous, int offense, bool predictionArsenal ) {
	// G_InitSessionData starts with zero. WP_InitForcePowers selects fast
	// for an unset preference. The full-arsenal fixture starts in medium.
	saberStyle_t style;
	style.saberAnimLevel = SpawnSaberStyle( !previous && predictionArsenal ? 2 : previous, offense );
	return style;
}
}
