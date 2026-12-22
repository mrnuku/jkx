#pragma once

#include "../../weapon/WeaponIdentity.h"

namespace jkx {

// Weapons carried by the arena infantry profiles after NPC_Begin.
// The arena treats the Academy Bryar slot as WP_BLASTER_PISTOL.
constexpr bool InfantryWeaponJK3MP( weapon_t weapon ) {
	return weapon == weapon_t::WP_BLASTER || weapon == weapon_t::WP_BLASTER_PISTOL ||
		   weapon == weapon_t::WP_BRYAR_PISTOL || weapon == weapon_t::WP_REPEATER || weapon == weapon_t::WP_FLECHETTE ||
		   weapon == weapon_t::WP_MELEE;
}

constexpr bool InfantryCloseJK3MP( bool crouched, bool saber, float distanceSq ) {
	return !crouched && distanceSq < ( saber ? 100 * 100 : 40 * 40 );
}

// NPC_CheckEnemyStealth fixes light at full and turning_rating at 5 in
// codemp. Even the crouched lower bound 5*.25*.9 exceeds both detection
// thresholds after the range, field of view and glass-aware LOS tests.
constexpr bool InfantryVisibleJK3MP( float distanceSq, float range ) {
	const float maximum = range > 1024 ? range : 1024;
	return distanceSq <= maximum * maximum;
}

constexpr bool InfantryAlternateJK3MP( weapon_t weapon, bool alternate, float distanceSq ) {
	// Raven clears the explosive alternate permanently when too close.
	return alternate &&
		   ( distanceSq >= 128 * 128 || ( weapon != weapon_t::WP_FLECHETTE && weapon != weapon_t::WP_REPEATER ) );
}

struct infantryBurstMP_t {
	int minimum;
	int maximum;
	int spacing;
};

constexpr infantryBurstMP_t InfantryBurstJK3MP( weapon_t weapon, bool alternate, int skill ) {
	switch ( weapon ) {
		case weapon_t::WP_MELEE:
			// NPC_ChangeWeapon leaves the initial burstSpacing at zero.
			return { 0, 0, 0 };
		case weapon_t::WP_REPEATER:
			return alternate ? infantryBurstMP_t{ 0, 0, 2000 } : infantryBurstMP_t{ 3, 10, 1500 - skill * 500 };
		case weapon_t::WP_BLASTER:
			return alternate ? infantryBurstMP_t{ 3, 3, 1500 - skill * 500 }
							 : infantryBurstMP_t{ 0, 0, 1000 - skill * 250 };
		case weapon_t::WP_FLECHETTE:
			return { 0, 0, alternate ? 2000 : 1000 };
		default:
			return { 0, 0, 1000 };
	}
}

constexpr bool InfantryClearJK3MP( bool enemy, bool hostile, bool damageable, bool glass, int health ) {
	return enemy || hostile || ( damageable && ( glass || health < 40 ) );
}

constexpr bool InfantryScoutJK3MP( bool chase, bool scripted, bool clear, int sinceClear ) {
	return chase && !scripted && !clear && sinceClear > 5000;
}

constexpr float InfantrySpreadJK3MP( weapon_t weapon, int index, float spread ) {
	// WP_FlechetteMainFire always sends the first pellet down the crosshair.
	return weapon == weapon_t::WP_FLECHETTE ? ( index == 0 ? 0.0f : 4.0f ) : spread;
}

} // namespace jkx
