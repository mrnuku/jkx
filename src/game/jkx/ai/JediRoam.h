#pragma once

#include "../gamesys/Timer.h"
#include "../weapon/WeaponIdentity.h"

namespace jkx {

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
