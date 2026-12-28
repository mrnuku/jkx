// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {
struct deployedBlast_t {
	int	 damage;
	int	 radius;
	bool ignorePlacer;
};

// WP_ExplosiveDie and laserTrapDelayedExplode test !attacker->s.number.
// Even in MP the reduction is specific to slot zero, not every player.
// Both fields are integers on gentity_t, including the radius.
constexpr deployedBlast_t DeployedBlast( gameVariant_t variant, int role, bool shotByZero, int damage, int radius ) {
	switch ( variant ) {
		case gameVariant_t::JK2SP:
		case gameVariant_t::JK3SP:
			if ( role != 1 && role != 2 ) {
				return { };
			}
			break;
		case gameVariant_t::JK2MP:
		case gameVariant_t::JK3MP:
			if ( role != 1 ) {
				// DetPackBlow has its own splash and no interception discount.
				return { };
			}
			damage = 105;
			radius = 256;
			break;
		default:
			return { };
	}
	const int divisor = shotByZero ? 3 : 1;
	return { damage / divisor, radius / divisor, variant == gameVariant_t::JK2SP };
}

constexpr bool LauncherLostTarget( gameVariant_t variant, bool alive, bool cloaked, bool npc = false ) {
	return !alive || ( npc && variant != gameVariant_t::JK3MP ) || ( variant == gameVariant_t::JK3MP && cloaked );
}

constexpr int launcherLifetimeMP = 10000;
constexpr int mineShotDelayMP	 = 100;
} // namespace jkx
