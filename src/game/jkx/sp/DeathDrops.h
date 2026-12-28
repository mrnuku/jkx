// Copyright (C) 2026 JKX
#pragma once

#include "../combat/HitRegion.h"
#include "../weapon/WeaponIdentity.h"

class idActor;
class idEntity;

namespace jkx {

constexpr const char *MarkAmmoDropSP( bool second, int roll, bool academy = false ) {
	if ( academy ) {
		return roll > 1 ? "jk3_mark_ammo_metallic_bolts" : second ? "jk3_mark_ammo_powercell" : "jk3_mark_ammo_blaster";
	}
	return roll > 1 ? "mark_ammo_metallic_bolts" : second ? "mark_ammo_powercell" : "mark_ammo_blaster";
}

// TossClientItems gives NPC weapons fixed quantities independent of how
// often they fired. A player's dropped weapon carries no spare ammunition.
constexpr int DeathDropCount( weapon_t weapon, bool academy, bool player ) {
	switch ( weapon ) {
		// Academy rejects the baton explicitly. Its old Bryar is above
		// MAX_PLAYER_WEAPONS, despite the old count case in the switch.
		case weapon_t::WP_STUN_BATON:
		case weapon_t::WP_BRYAR_PISTOL:
			return academy ? -1 : ( player ? 0 : 20 );
		case weapon_t::WP_DISRUPTOR:
		case weapon_t::WP_REPEATER:
			return player ? 0 : 20;
		case weapon_t::WP_BLASTER:
			return player ? 0 : 15;
		case weapon_t::WP_BOWCASTER:
			return player ? 0 : 5;
		case weapon_t::WP_DEMP2:
			return player ? 0 : 10;
		case weapon_t::WP_FLECHETTE:
			return player ? 0 : 30;
		case weapon_t::WP_ROCKET_LAUNCHER:
		case weapon_t::WP_TRIP_MINE:
			return player ? 0 : 3;
		case weapon_t::WP_THERMAL:
			return player ? 0 : 4;
		case weapon_t::WP_DET_PACK:
			return player ? 0 : 1;
		case weapon_t::WP_CONCUSSION:
			if ( academy ) {
				return player ? 0 : 200;
			}
			return -1;
		default:
			return -1;
	}
}

// The loose belt in Outcast is ammo. Academy leaves the three explosive
// weapon models upright. Both avoid rolling a bowcaster onto its side.
constexpr bool DropOnSide( weapon_t weapon, bool academy ) {
	return weapon != weapon_t::WP_BOWCASTER && weapon != weapon_t::WP_THERMAL &&
		   ( !academy || ( weapon != weapon_t::WP_TRIP_MINE && weapon != weapon_t::WP_DET_PACK ) );
}

constexpr bool CanRecoverDrop( int age, bool fromPlayer ) {
	return !fromPlayer && age >= 3000;
}

// Leave the primary hilt with the hand for a potential saber amputation.
// Academy also tests the adjoining arm and diagonal torso entry regions.
constexpr bool ReserveSaberForCut( bool academy, hitLoc_t hit ) {
	return hit == HL_HAND_RT || ( academy && ( hit == HL_CHEST_RT || hit == HL_ARM_RT || hit == HL_BACK_LT ) );
}

idEntity *TossClientItems( idActor &actor, idEntity *inflictor, hitLoc_t hit, const char *damageDefName );
}
