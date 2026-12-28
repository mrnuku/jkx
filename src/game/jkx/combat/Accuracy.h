// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"
#include "../weapon/WeaponIdentity.h"

namespace jkx {
// LogAccuracyHit is evaluated before damage. A killing hit counts, but
// another contact with the same corpse does not.
constexpr bool LogAccuracyHit( bool damageable, bool self, bool targetClient, bool attackerClient, int health,
							   bool sameTeam ) {
	return damageable && !self && targetClient && attackerClient && health > 0 && !sameTeam;
}

constexpr bool AccuracyImpact( bool multiplayer, bool originalOwner, bool eligible, int hits ) {
	// Only the campaigns reject a bolt transferred to a different wielder.
	// In multiplayer the current owner scores once across impact and splash.
	return eligible && ( multiplayer ? hits == 0 : originalOwner );
}

constexpr bool AccuracyLoggableWeapon( gameTitle_t title, weapon_t weapon, bool altFire ) {
	switch ( weapon ) {
		case weapon_t::WP_BRYAR_PISTOL:
		case weapon_t::WP_BLASTER:
		case weapon_t::WP_DISRUPTOR:
		case weapon_t::WP_BOWCASTER:
		case weapon_t::WP_ROCKET_LAUNCHER:
			return true;
		case weapon_t::WP_BLASTER_PISTOL:
		case weapon_t::WP_CONCUSSION:
			return title == GAME_JK3;
		case weapon_t::WP_REPEATER:
		case weapon_t::WP_DEMP2:
		case weapon_t::WP_FLECHETTE:
			return !altFire;
		default:
			return false;
	}
}

constexpr int MissionShots( gameTitle_t title, weapon_t weapon, bool altFire, int count ) {
	// FireWeapon leaves these volleys to the individual launch routines.
	// The two flechette grenades count as shots even though their MOD is excluded.
	if ( weapon == weapon_t::WP_FLECHETTE || ( weapon == weapon_t::WP_BOWCASTER && !altFire ) ) {
		return count;
	}
	return AccuracyLoggableWeapon( title, weapon, altFire ) ? 1 : 0;
}

constexpr int AccuracyShotsMP( weapon_t weapon ) {
	// Both MP releases charge FLECHETTE_SHOTS even for secondary fire.
	if ( weapon == weapon_t::WP_SABER || weapon == weapon_t::WP_STUN_BATON || weapon == weapon_t::WP_MELEE ) {
		return 0;
	}
	return weapon == weapon_t::WP_FLECHETTE ? 5 : 1;
}
} // namespace jkx
