// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {
struct batonStrike_t {
	float radius;
	float reach;
	int	  damage;
	int	  shock;
};

// Arena punches share WP_FireStunBaton's muzzle, sweep and contact hull.
constexpr batonStrike_t BatonStrike( gameVariant_t variant ) {
	return variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP ? batonStrike_t{ 6, 8, 20, 700 }
																			  : batonStrike_t{ 5, 25, 22, 1500 };
}

// WP_FireStunBaton allows animal and flier shocks, not mechanical fighters.
constexpr bool BatonMountShockJK3MP( bool vehicle, bool animal, bool flier ) {
	return !vehicle || animal || flier;
}

constexpr int PunchDamageJK3MP( int punch, bool heavy ) {
	return ( punch == 2 ? 12 : 10 ) * ( heavy ? 2 : 1 );
}
}
