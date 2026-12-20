#pragma once

#include "../combat/HitRegion.h"
#include "../weapon/WeaponIdentity.h"

class idActor;
class idEntity;

namespace jkx {

// TossClientItems gives NPC weapons fixed quantities independent of how
// often they fired. A player's dropped weapon carries no spare ammunition.
constexpr int DeathDropCount( weapon_t weapon, bool academy, bool player ) {
	switch ( weapon ) {
		case weapon_t::WP_BRYAR_PISTOL:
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

// Leave the primary hilt with the hand for a potential saber amputation.
// Academy also tests the adjoining arm and diagonal torso entry regions.
constexpr bool ReserveSaberForCut( bool academy, hitLoc_t hit ) {
	return hit == HL_HAND_RT || ( academy && ( hit == HL_CHEST_RT || hit == HL_ARM_RT || hit == HL_BACK_LT ) );
}

void TossClientItems( idActor &actor, idEntity *inflictor, hitLoc_t hit, const char *damageDefName );
}
