// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"
#include "../gamesys/Timer.h"
#include "../weapon/WeaponIdentity.h"

namespace jkx {

// NPC_SetMiscDefaultData initializes saber users after equipping them.
// TIMER_Set with zero duration holds through this tick. Deleting the keys
// would let an immediate decision spend a roam draw too early.
template<class Dict> inline void JediClearTimers( Dict &timers, gameVariant_t variant, int now ) {
	if ( variant != gameVariant_t::JK2SP && variant != gameVariant_t::JK3SP && variant != gameVariant_t::JK3MP ) {
		return;
	}
	static const char *const common[] = {
		"roamTime",	 "chatter",		  "strafeLeft",		 "strafeRight",		 "noStrafe",		  "walking",
		"taunting",	 "parryTime",	  "parryReCalcTime", "forceJumpChasing", "jumpChaseDebounce", "moveforward",
		"moveback",	 "movenone",	  "moveright",		 "moveleft",		 "movecenter",		  "saberLevelDebounce",
		"noRetreat", "holdLightning", "noturn" };
	for ( const char *key : common ) {
		timers.SetInt( key, now );
	}
	if ( variant != gameVariant_t::JK2SP ) {
		timers.SetInt( "gripping", now );
		timers.SetInt( "draining", now );
	}
	if ( variant == gameVariant_t::JK3SP ) {
		timers.SetInt( "specialEvasion", now );
	}
}

constexpr int JediRoamDeadline( int now, int random0to3000 ) {
	return now + 2000 + random0to3000;
}

// Patrol, follow, victory and combat all spend the same roam timer. Draw
// the next interval only on expiry, even if the current weapon adds nothing.
template<class Dict, class Random> inline bool JediRefreshRoam( Dict &timers, int now, Random &random ) {
	if ( !TimerDone( timers, "roamTime", now ) ) {
		return false;
	}
	timers.SetInt( "roamTime", JediRoamDeadline( now, random( 3001 ) ) );
	return true;
}

constexpr int JediRoamAggression( weapon_t weapon, bool saberActive, int reach, int attackUntil, int now,
								  bool academyCampaign ) {
	if ( weapon == weapon_t::WP_SABER ) {
		return saberActive ? 1 : 2;
	}
	// Only the Academy campaign adds its pistol and concussion rifle.
	// Close when the opponent stops firing or has too little deflection
	// room. Raven applies both increases if both conditions are true.
	if ( ( weapon >= weapon_t::WP_BRYAR_PISTOL && weapon <= weapon_t::WP_ROCKET_LAUNCHER ) ||
		 ( academyCampaign && ( weapon == weapon_t::WP_BLASTER_PISTOL || weapon == weapon_t::WP_CONCUSSION ) ) ) {
		return int( attackUntil < now ) + int( reach < 256 );
	}
	return 0;
}

} // namespace jkx
