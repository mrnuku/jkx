// Copyright (C) 2026 JKX
#pragma once

#include "../ItemDefinitions.h"

namespace jkx {
// ai_wpnav.c uses the same item priorities in both titles. These are
// navigation weights, independent of the bot's combat weapon preferences.
constexpr int BotGoalWeight( const arenaItemDef_t &item, bool academy ) {
	if ( !item.index[ academy ] ) {
		return 0;
	}
	const int tag = item.tag[ academy ];
	switch ( item.type ) {
		case arenaItemType_t::WEAPON: {
			// WP_MELEE shifts the contiguous blaster through det-pack range.
			constexpr int weights[] = { 3, 5, 4, 6, 7, 8, 9, 3, 3, 3 };
			const int	  index		= tag - ( academy ? 5 : 4 );
			return index >= 0 && index < 10 ? weights[ index ] : 0;
		}
		case arenaItemType_t::AMMO:
			return 3;
		case arenaItemType_t::HOLDABLE:
			return tag == 1 || tag == 2 || tag == 3 || tag == 6 ? 2 : 0;
		case arenaItemType_t::POWERUP:
			return tag == 15 ? 2 : 5;
		default:
			return 0;
	}
}

constexpr bool BotHasGoalAmmo( int reserve ) {
	return reserve > 10;
}

// Academy's dispenser-only ammo_all has giTag -1. BotHasAssociated
// cannot read a single ammo pool for it. Never subscript ammo with that tag.
constexpr bool BotHasAmmoItemMP( int tag, int reserve ) {
	return tag < 0 || ( tag == 1 && reserve < 0 ) || BotHasGoalAmmo( reserve );
}

constexpr int BotIdleScore( float weight, int distance ) {
	// TotalTrailDistance returns -1 for a forbidden leg. Shorter valid
	// differences only count in whole increments of 10,000 units.
	return distance < 0 ? 0 : static_cast<int>( weight - distance / 10000 );
}
}
