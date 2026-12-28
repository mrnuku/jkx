// Copyright (C) 2026 JKX
#pragma once

#include "ItemDefinitions.h"

namespace jkx {
// Both MP games use the ammo delay for explosive weapons. GT_TEAM is
// the only mode that replaces g_weaponRespawn with the fixed team time.
constexpr int ArenaRespawnBase( const arenaItemDef_t &item, bool academy, bool teamDeathmatch, int weaponDelay ) {
	switch ( item.type ) {
		case arenaItemType_t::WEAPON:
			if ( item.slot[ academy ] >= 9 && item.slot[ academy ] <= 11 ) {
				return 40;
			}
			return teamDeathmatch ? 30 : weaponDelay;
		case arenaItemType_t::ARMOR:
			return 20;
		case arenaItemType_t::HEALTH:
			return item.quantity == 100 ? 120 : 30;
		case arenaItemType_t::HOLDABLE:
			return 60;
		case arenaItemType_t::AMMO:
			return 40;
		case arenaItemType_t::POWERUP:
			return 120;
		default:
			return 0;
	}
}

// Pickup_Powerup and the mega-health branch never call adjustRespawnTime.
constexpr bool AdaptivePickupMP( const arenaItemDef_t &item ) {
	return item.type != arenaItemType_t::POWERUP && !( item.type == arenaItemType_t::HEALTH && item.quantity == 100 );
}

constexpr int AdjustRespawnTimeMP( int seconds, bool adapt, int playing ) {
	if ( !adapt ) {
		return seconds;
	}
	float time = float( seconds );
	if ( playing > 32 ) {
		time *= 0.25f;
	} else if ( playing > 12 ) {
		// Preserve the shipped formula, including the jump at 13 players.
		time = float( time * ( 20.0 / float( playing + 8 ) ) );
	} else if ( playing > 4 ) {
		time = float( time * ( 8.0 / float( playing + 4 ) ) );
	}
	return time < 1.0f ? 1 : int( time );
}

// Touch_Item assigns wait and the randomized result to an integer in
// separate steps. Only the random branch forces a minimum of one second.
constexpr int ArenaRespawnTime( int adjusted, float wait, float random, float draw ) {
	if ( !adjusted || wait == -1.0f ) {
		return 0;
	}
	const int seconds = wait ? int( wait ) : adjusted;
	if ( !random ) {
		return seconds > 0 ? seconds : 0;
	}
	const int varied = int( seconds + draw * random );
	return varied > 0 ? varied : 1;
}

// G_FindTeams prepends slaves to the master, reversing their spawn order.
constexpr int ArenaTeamIndex( int count, int choice ) {
	return choice ? count - choice : 0;
}
}
