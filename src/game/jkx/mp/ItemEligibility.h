// Copyright (C) 2026 JKX
#pragma once

#include "ItemDefinitions.h"

namespace jkx {
// G_SpawnGEntityFromSpawnVars evaluates these before G_SpawnItem registers
// the item. Duel and Power Duel are below GT_TEAM in the retail enum.
constexpr bool ExcludeArenaItem( bool teamGame, int notFree, int notTeam ) {
	return ( teamGame ? notTeam : notFree ) != 0;
}

// FinishSpawningItem removes these after media registration. A disabled
// Force mask suppresses Force powerups even if only one power was disabled.
constexpr bool InhibitArenaItemForMode( const arenaItemDef_t &item, bool academy, bool duel, bool siege,
										bool forceDisabled ) {
	const int tag = item.tag[ academy ];
	switch ( item.type ) {
		case arenaItemType_t::HEALTH:
		case arenaItemType_t::ARMOR:
			return duel;
		case arenaItemType_t::HOLDABLE:
			// Tag 4 is Outcast's datapad but Academy's large medpac.
			return duel && ( tag == 3 || ( academy && tag == 4 ) );
		case arenaItemType_t::POWERUP:
			return ( academy && siege ) || ( forceDisabled && tag >= 12 && tag <= 14 );
		default:
			return false;
	}
}

// BG_CanItemBeGrabbed tests the carried bit, not an already deployed
// seeker drone or sentry. PM_ItemUsable checks deployment separately.
constexpr bool CanCarryHoldableMP( int health, bool spectator, bool carried ) {
	return health > 0 && !spectator && !carried;
}
}
