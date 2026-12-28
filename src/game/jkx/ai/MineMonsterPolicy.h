// Copyright (C) 2026 JKX
#pragma once

#include "../weapon/WeaponIdentity.h"

namespace jkx {

struct mineAttack_t {
	const char *animation;
	int			duration;
	int			impact;
	int			damage;
};

// Keep Raven's short circuit: an elevated enemy gets a separate chance
// at the leap before the ordinary attack draw.
template<class Draw> constexpr mineAttack_t MineAttack( float height, Draw &draw ) {
	if ( ( height > 10 && draw( ) > 0.1f ) || draw( ) > 0.8f ) {
		return { "BOTH_ATTACK4", 1750 + static_cast<int>( draw( ) * 200 ), 950, 10 };
	}
	if ( draw( ) > 0.5f ) {
		if ( draw( ) > 0.8f ) {
			return { "BOTH_ATTACK3", 850, 400, 10 };
		}
		return { "BOTH_ATTACK1", 850, 450, 5 };
	}
	return { "BOTH_ATTACK2", 1250, 700, 5 };
}

constexpr bool MineSensePlayer( float distanceSquared ) {
	return distanceSquared < 256 * 256;
}

constexpr bool MineAdvance( float distanceSquaredXY, bool waiting, bool attackDone ) {
	return ( distanceSquaredXY > 54 * 54 || waiting ) && attackDone;
}

constexpr int MinePainDuration( int damage ) {
	return damage >= 10 ? 1350 : 0;
}

constexpr bool MineWeaponAllowsSP( bool academy, weapon_t weapon ) {
	return weapon != weapon_t::WP_SABER &&
		   ( !academy || ( weapon != weapon_t::WP_TUSKEN_RIFLE && weapon != weapon_t::WP_TUSKEN_STAFF &&
						   weapon != weapon_t::WP_NOGHRI_STICK ) );
}

// Only Academy SP uses STEER::Reached. Outcast uses an unflagged
// NAV_HitNavGoal, where the radius expands a box about the target.
constexpr bool MineReachedSP( bool academy, float distanceSquared, bool inside, bool overlap ) {
	return academy ? distanceSquared < 128 * 128 || inside : overlap;
}

constexpr bool MineRunSP( bool moving, bool goal, bool noRun ) {
	return moving && goal && !noRun;
}

}
