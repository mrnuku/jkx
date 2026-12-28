// Copyright (C) 2026 JKX
#pragma once
#include "../weapon/JK2CombatPolicy.h"
#include "../jk3mp/Pistol.h"

namespace jkx {
// Both arena games use WP_FireBryarPistol for the charged bolt. Academy
// shares the projectile between its starting pistol and WP_BRYAR_OLD.
constexpr int pistolSpeedMP = 1600;

constexpr int PistolDamageMP( bool alternate, int charge ) {
	return !alternate ? 10 : charge <= 1 ? 15 : 17 * charge;
}

constexpr float PistolRadiusMP( int charge ) {
	return charge * 0.5f;
}

// The arena inventory keeps the sidearm at native slot zero. Raven's
// WP_NONE is a distinct, unselectable identity in both CG_WeaponSelectable paths.
constexpr weapon_t ArenaWeapon( int slot, bool academy ) {
	if ( academy ) {
		switch ( slot ) {
			case 0:
				return weapon_t::WP_BLASTER_PISTOL;
			case 13:
				return weapon_t::WP_BRYAR_PISTOL;
			case 14:
				return weapon_t::WP_CONCUSSION;
			case 15:
				return weapon_t::WP_STUN_BATON;
		}
	}
	constexpr weapon_t weapons[] = { weapon_t::WP_BRYAR_PISTOL, weapon_t::WP_BLASTER,	weapon_t::WP_SABER,
									 weapon_t::WP_DISRUPTOR,	weapon_t::WP_BOWCASTER, weapon_t::WP_REPEATER,
									 weapon_t::WP_DEMP2,		weapon_t::WP_FLECHETTE, weapon_t::WP_ROCKET_LAUNCHER,
									 weapon_t::WP_THERMAL,		weapon_t::WP_TRIP_MINE, weapon_t::WP_DET_PACK };
	if ( slot == 12 ) {
		return academy ? weapon_t::WP_MELEE : weapon_t::WP_STUN_BATON;
	}
	return slot >= 0 && slot < 12 ? weapons[ slot ] : weapon_t::WP_NONE;
}

// CG_NextWeapon_f / CG_PrevWeapon_f follow weapon ordinals, not native
// impulse numbers. Academy inserts the concussion rifle before rockets and
// old Bryar after detpacks.
constexpr int ArenaCycleStep( int selected, bool next, bool academy = false ) {
	constexpr int outcast[]		= { 12, 2, 0, 1, 3, 4, 5, 6, 7, 8, 9, 10, 11 };
	constexpr int jediAcademy[] = { 15, 12, 2, 0, 1, 3, 4, 5, 6, 7, 14, 8, 9, 10, 11, 13 };
	const int	 *order			= academy ? jediAcademy : outcast;
	const int	  count			= academy ? 16 : 13;
	for ( int i = 0; i < count; ++i ) {
		if ( order[ i ] == selected ) {
			return order[ ( i + ( next ? 1 : count - 1 ) ) % count ];
		}
	}
	return -1;
}

// Raven's weapon command uses SP numbering, with the first key shared
// by saber and close combat. Academy's weaponclean accepts MP numbers.
constexpr int ArenaSelection( bool academy, bool clean, int number, bool saberOwned ) {
	if ( number < 1 || ( clean && !academy ) ) {
		return -1;
	}
	if ( number == 1 ) {
		return saberOwned ? 2 : 12;
	}
	if ( clean ) {
		if ( number <= 3 ) {
			return number == 2 ? 12 : 2;
		}
		number -= 2;
	}
	if ( number <= 3 ) {
		return number - 2;
	}
	// Outcast permits WP_DET_PACK+1 through the range check, then
	// wraps it into the explosive group instead of selecting the gun.
	if ( !academy && number == 13 ) {
		return 9;
	}
	if ( academy && ( number == 13 || number == 14 ) ) {
		return number == 13 ? 14 : 13;
	}
	return number <= 12 ? number - 1 : -1;
}

constexpr int ArenaExplosiveCandidate( bool academy, int current, int requested, int attempt, bool wrapped = false ) {
	if ( requested < 9 || requested > 11 || attempt < 0 || attempt >= 3 ) {
		return -1;
	}
	if ( current >= 9 && current <= 11 ) {
		return 9 + ( current - 9 + 1 + attempt ) % 3;
	}
	// Outcast stops at prenum when entering from outside the group,
	// except when prenum was already beyond the last explosive.
	// Academy always searches from thermal, even when asked for a mine.
	return academy || wrapped ? 9 + attempt : attempt == 0 ? requested : -1;
}

// MP weaponData (bg_weapons.c). A zero interval leaves the existing
// execution profile in charge, including charge-release rules below.
struct fireRule_t {
	int energyPerShot;
	int fireTime;
	int numProjectiles = 1;
};

constexpr fireRule_t FireRule( weapon_t weapon, bool altFire, bool academy = false, bool siege = false ) {
	switch ( weapon ) {
		case weapon_t::WP_BLASTER:
			return altFire ? fireRule_t{ 3, 150 } : fireRule_t{ 2, 350 };
		case weapon_t::WP_REPEATER:
			return altFire ? fireRule_t{ academy ? 15 : 8, 800 } : fireRule_t{ 1, 100 };
		case weapon_t::WP_FLECHETTE:
			return altFire ? fireRule_t{ 15, 800, 2 } : fireRule_t{ 10, 700, 5 };
		case weapon_t::WP_ROCKET_LAUNCHER:
			return altFire ? fireRule_t{ 2, 1200 } : fireRule_t{ 1, 900 };
		case weapon_t::WP_THERMAL:
		case weapon_t::WP_TRIP_MINE:
			return { 1, altFire ? 400 : 800 };
		case weapon_t::WP_DET_PACK:
			// Academy PM_Weapon doubles only the Siege planting delay to curb
			// rapid placement. Remote detonation still costs no ammunition.
			return altFire ? fireRule_t{ 0, 400 } : fireRule_t{ 1, academy && siege ? 1600 : 800 };
		case weapon_t::WP_BRYAR_PISTOL:
			return { 2, 400 };
		case weapon_t::WP_BLASTER_PISTOL:
			return academy ? fireRule_t{ 0, pistolIntervalJK3MP } : fireRule_t{ };
		case weapon_t::WP_CONCUSSION:
			return academy ? ( altFire ? fireRule_t{ 50, 1200 } : fireRule_t{ 40, 800 } ) : fireRule_t{ };
		case weapon_t::WP_STUN_BATON:
		case weapon_t::WP_MELEE:
			return academy ? fireRule_t{ 0, 400 } : fireRule_t{ };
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

// CG_OutOfAmmoChange skips just these four explosives when the player
// requests safe switching. Academy can still pick the concussion rifle.
constexpr bool AutoSwitchCandidate( weapon_t weapon, weapon_t empty, bool safe ) {
	return weapon != empty && ( !safe || weapon < weapon_t::WP_ROCKET_LAUNCHER || weapon > weapon_t::WP_DET_PACK );
}

// PmoveSingle filters movement before speed, scope toggles and PM_Weapon.
// Outcast holds the shooter still. Academy lets the shooter walk out of
// the charge but keeps the scope up and cancels the weapon sound.
struct disruptorCommand_t {
	bool stop;
	bool clearUp;
	bool cancel;
	bool unzoom;
};

constexpr disruptorCommand_t DisruptorCommandMP( bool academy, bool scoped, bool charging, bool horizontal, int up ) {
	const bool moving = horizontal || up > 0;
	if ( !academy ) {
		return { charging, charging && up > 0, false, !charging && moving };
	}
	const bool cancel = charging && moving;
	return { false, cancel || ( scoped && up > 0 ), cancel, false };
}

constexpr bool DisruptorSlowMP( bool academy, bool scoped, int lockTime, int now ) {
	return academy && scoped && lockTime < now;
}

// PM_Weapon still decrements weaponTime in the command that cancelled the charge.
constexpr int DisruptorRecoveryMP( int now, int msec ) {
	return now + 1000 - msec;
}

constexpr bool DisruptorBlockedMP( bool academy, bool scoped, bool horizontal, int up ) {
	return academy && scoped && ( horizontal || up > 0 );
}

// Raven MP bg_weapons.c and PM_DoChargedWeapons. The last shot is paid on release.
struct chargeRule_t {
	int	 energyPerShot;
	int	 fireTime;
	int	 chargeSubTime;
	int	 chargeSub;
	int	 maxCharge;
	bool timedRelease;

	constexpr bool Hold( int now, int start, int ammo, int &subtractTime, int &cost ) const {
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

// The weapon firing routines use elapsed time, not the remaining ammo or
// the number of PM_DoChargedWeapons debits. Siege can hold the scope long
// after its last debit to reach the higher disintegration threshold.
constexpr int DisruptorMaximumMP( bool siege ) {
	return siege ? 200 : 60;
}

constexpr int DisruptorChargeMP( int held, bool siege ) {
	const int count = held / 50 * 2;
	const int limit = DisruptorMaximumMP( siege );
	return count < 1 ? 1 : count < limit ? count : limit;
}

constexpr int DisruptorTracesMP( int charge ) {
	return charge < 10 ? 1 : charge < 20 ? 2 : 3;
}

constexpr int DempChargeMP( int held ) {
	const int count = held / 700;
	return count < 1 ? 1 : count < 3 ? count : 3;
}

constexpr chargeRule_t ChargeRule( weapon_t weapon, bool = false ) {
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
constexpr int ShotCost( weapon_t weapon, bool altFire, bool academy = false ) {
	const fireRule_t base = FireRule( weapon, altFire, academy );
	return base.fireTime ? base.energyPerShot : ChargeRule( weapon, academy ).energyPerShot;
}

constexpr int MinimumAmmo( weapon_t weapon, bool academy = false ) {
	if ( weapon == weapon_t::WP_DET_PACK ) {
		return 1;
	}
	const int primary	= ShotCost( weapon, false, academy );
	const int alternate = ShotCost( weapon, true, academy );
	return primary < alternate ? primary : alternate;
}

constexpr bool WeaponSelectable( weapon_t weapon, int ammo, bool planted, bool academy = false ) {
	return weapon != weapon_t::WP_NONE &&
		   ( ammo < 0 || ammo >= MinimumAmmo( weapon, academy ) || ( weapon == weapon_t::WP_DET_PACK && planted ) );
}

// Both MP titles share the countdown. Only Outcast calls Release from the input path.
struct thermalRule_t {
	static constexpr int fuse	 = 3000;
	static constexpr int warning = 500;

	static bool Release( int heldMsec ) {
		return heldMsec > 5000;
	}
};
}
