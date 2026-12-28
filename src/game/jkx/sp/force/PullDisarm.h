// Copyright (C) 2026 JKX
#pragma once

#include "../../weapon/WeaponIdentity.h"

namespace jkx {

// ForceThrow uses InFront in the horizontal plane. Rank one only
// knocks a target down. In Academy actors forbidden to flee cannot
// run after a lost weapon, so Raven lets them keep it.
constexpr bool PullDisarmsSP( weapon_t weapon, int rank, float facing, bool academy, bool noFlee,
							  bool protectedClass ) {
	return rank > 1 && facing > 0.0f && weapon != weapon_t::WP_NONE && weapon != weapon_t::WP_SABER &&
		   weapon != weapon_t::WP_MELEE && weapon != weapon_t::WP_THERMAL &&
		   !( academy && ( noFlee || protectedClass || weapon == weapon_t::WP_CONCUSSION ) );
}

// WP_DropWeapon uses the unnormalized displacement, before ForceThrow
// computes the character's impulse. A weapon always arcs up first.
constexpr float PullWeaponLiftSP( float height ) {
	return height * 3.0f < 150.0f ? 150.0f : height * 3.0f;
}

} // namespace jkx
