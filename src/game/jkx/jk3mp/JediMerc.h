// Copyright (C) 2026 JKX
#pragma once

#include "../mp/ForceLoadout.h"
#include "../mp/ItemDefinitions.h"

namespace jkx {
// WP_HasForcePowers ignores the compulsory first level of jump, but
// even a single saber skill makes this player a Jedi.
constexpr bool CountsAsForcePowerJK3MP( int power, int rank ) {
	return rank > ( power == forceLoadout_t::Levitation ? 1 : 0 );
}

constexpr int ForceTeamJK3MP( int firstTeam, bool firstUsesForce ) {
	return firstUsesForce ? firstTeam : 1 - firstTeam;
}

constexpr int MercWeaponsJK3MP( int disabled ) {
	return ( 1 << 12 ) | ( ( disabled & ( 1 << 4 ) ) ? 0 : 1 ) | ( ( disabled & ( 1 << 5 ) ) ? 0 : ( 1 << 1 ) ) |
		   ( ( disabled & ( 1 << 7 ) ) ? 0 : ( 1 << 4 ) );
}

constexpr bool JediMercPickupJK3MP( bool jedi, arenaItemType_t type, int tag ) {
	if ( type == arenaItemType_t::TEAM || type == arenaItemType_t::ARMOR ) {
		return true;
	}
	const bool forceItem = ( type == arenaItemType_t::WEAPON && tag == 3 ) ||
						   ( type == arenaItemType_t::HOLDABLE && tag == 1 ) ||
						   ( type == arenaItemType_t::POWERUP && tag != 15 );
	return jedi == forceItem;
}
} // namespace jkx
