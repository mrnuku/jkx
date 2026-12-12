#pragma once
#include "../weapon/JK2CombatPolicy.h"

namespace jkx {
// Raven JK2MP bg_weapons.c and PM_DoChargedWeapons. The last shot is paid on release.
struct chargeRule_t {
	int	 energyPerShot;
	int	 fireTime;
	int	 chargeSubTime;
	int	 chargeSub;
	int	 maxCharge;
	bool timedRelease;

	bool Hold( int now, int start, int ammo, int &subtractTime, int &cost ) const {
		cost = 0;
		if ( now == start ) {
			subtractTime = start + chargeSubTime;
		}
		if ( ( timedRelease && now - start > 5000 ) || ( ammo >= 0 && ammo < chargeSub + energyPerShot ) ) {
			return false;
		}
		if ( now - start < maxCharge && subtractTime < now ) {
			subtractTime = now + chargeSubTime;
			if ( ammo >= 0 ) {
				cost = chargeSub;
			}
		}
		return true;
	}
};

constexpr chargeRule_t ChargeRule( weapon_t weapon ) {
	switch ( weapon ) {
		case weapon_t::WP_BRYAR_PISTOL:
			return { 2, 400, 200, 1, 1500, true };
		case weapon_t::WP_BOWCASTER:
			return { 5, 1000, 400, 5, 1700, true };
		case weapon_t::WP_DEMP2:
			return { 6, 900, 250, 3, 2100, true };
		case weapon_t::WP_DISRUPTOR:
			return { 6, 1300, 200, 3, 1700, false };
		default:
			return { };
	}
}
}
