#pragma once
#include "../weapon/JK2CombatPolicy.h"

namespace jkx {
// JK2MP weaponData (bg_weapons.c). A zero interval leaves the existing
// execution profile in charge, including charge-release rules below.
struct fireRule_t {
	int energyPerShot;
	int fireTime;
	int numProjectiles = 1;
};

constexpr fireRule_t FireRule( weapon_t weapon, bool altFire ) {
	switch ( weapon ) {
		case weapon_t::WP_BLASTER:
			return altFire ? fireRule_t{ 3, 150 } : fireRule_t{ 2, 350 };
		case weapon_t::WP_REPEATER:
			return altFire ? fireRule_t{ 8, 800 } : fireRule_t{ 1, 100 };
		case weapon_t::WP_FLECHETTE:
			return altFire ? fireRule_t{ 15, 800, 2 } : fireRule_t{ 10, 700, 5 };
		case weapon_t::WP_ROCKET_LAUNCHER:
			return altFire ? fireRule_t{ 2, 1200 } : fireRule_t{ 1, 900 };
		case weapon_t::WP_BRYAR_PISTOL:
			return { 2, 400 };
		case weapon_t::WP_BOWCASTER:
			return altFire ? fireRule_t{ 5, 750 } : fireRule_t{ };
		case weapon_t::WP_DEMP2:
			return altFire ? fireRule_t{ } : fireRule_t{ 8, 500 };
		case weapon_t::WP_DISRUPTOR:
			return altFire ? fireRule_t{ } : fireRule_t{ 5, 600 };
		default:
			return { };
	}
}

// CG_OutOfAmmoChange iterates down from the det pack and skips all
// four explosives when the player requests safe switching.
constexpr bool AutoSwitchCandidate( weapon_t weapon, weapon_t empty, bool safe ) {
	return weapon != empty && ( !safe || weapon < weapon_t::WP_ROCKET_LAUNCHER );
}

// PM_DoChargedWeapons retains a target for 500 ms. CG_DrawRocketLocking
// fills eight wedges, but WP_FireRocket needs ten before guiding.
struct rocketLock_t {
	static constexpr int wedge	  = 75;
	static constexpr int feedback = 8 * wedge;
	static constexpr int guidance = 10 * wedge;

	static bool Retain( int now, int lastSeen ) {
		return now - lastSeen <= 500;
	}
};

// PM_Weapon and thermalDetonatorExplode (JK2MP).
struct thermalRule_t {
	static constexpr int fuse	 = 3000;
	static constexpr int warning = 500;

	static bool Release( int heldMsec ) {
		return heldMsec > 5000;
	}
};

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

// PM_Weapon and CG_WeaponSelectable use the initial cost, independent
// of extra charge ticks. Empty detonators require an existing pack.
constexpr int ShotCost( weapon_t weapon, bool altFire ) {
	if ( weapon == weapon_t::WP_THERMAL || weapon == weapon_t::WP_TRIP_MINE ) {
		return 1;
	}
	if ( weapon == weapon_t::WP_DET_PACK ) {
		return altFire ? 0 : 1;
	}
	const int base = FireRule( weapon, altFire ).energyPerShot;
	return base ? base : ChargeRule( weapon ).energyPerShot;
}

constexpr int MinimumAmmo( weapon_t weapon ) {
	if ( weapon == weapon_t::WP_DET_PACK ) {
		return 1;
	}
	const int primary	= ShotCost( weapon, false );
	const int alternate = ShotCost( weapon, true );
	return primary < alternate ? primary : alternate;
}

constexpr bool WeaponSelectable( weapon_t weapon, int ammo, bool planted ) {
	return ammo < 0 || ammo >= MinimumAmmo( weapon ) || ( weapon == weapon_t::WP_DET_PACK && planted );
}
}
