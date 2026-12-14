#pragma once
#include "../../weapon/WeaponIdentity.h"

namespace jkx {
// Academy NPC_RunBehavior handles the Tusken and Noghri weapons before troop groups.
enum class infantryAttack_t {
	Chase,
	Strike,
	Alternate,
	Sniper
};

constexpr infantryAttack_t TuskenAttack( bool rifle, bool altFire, float enemyDist, float boundsMin, int unseenTime ) {
	if ( rifle && altFire ) {
		return infantryAttack_t::Sniper;
	}
	if ( enemyDist >= boundsMin + 65.0f && ( !rifle || unseenTime >= 3000 ) ) {
		return infantryAttack_t::Chase;
	}
	return enemyDist > boundsMin + 40.0f ? infantryAttack_t::Alternate : infantryAttack_t::Strike;
}

constexpr bool NoghriMelee( float enemyDistSquared ) {
	return enemyDistSquared < 48 * 48;
}
}
