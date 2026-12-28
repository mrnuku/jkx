// Copyright (C) 2026 JKX
#pragma once
#include "ItemDefinitions.h"
#include "../GameVariant.h"

namespace jkx {
// Native peers read the same converted map. Retain the retail item indices
// for this map load without adding a config string to Q4's wire format.
struct arenaPrecache_t {
	bool academy															= false;
	bool registered[ sizeof( arenaItems ) / sizeof( arenaItems[ 0 ] ) + 1 ] = { };

	constexpr void RegisterItem( const arenaItemDef_t *item ) {
		if ( item && item->index[ academy ] ) {
			registered[ item->index[ academy ] ] = true;
		}
	}

	constexpr void ClearRegisteredItems( gameVariant_t variant, bool siege ) {
		*this	= { };
		academy = variant == gameVariant_t::JK3MP;
		if ( !academy && variant != gameVariant_t::JK2MP ) {
			return;
		}
		RegisterItem( FindWeaponForSlotMP( 0, academy ) );
		RegisterItem( FindWeaponForSlotMP( 2, academy ) );
		RegisterItem( FindWeaponForSlotMP( 12, academy ) );
		if ( academy ) {
			RegisterItem( FindWeaponForSlotMP( 15, true ) );
			if ( siege ) {
				// G_PrecacheDispensers runs even when neither team carries one.
				RegisterItem( FindItemByTagMP( arenaItemType_t::HEALTH, 0, true ) );
				RegisterItem( FindItemByTagMP( arenaItemType_t::AMMO, -1, true ) );
				// SP_worldspawn precaches the E-Web turret even on Siege maps
				// with no class carrying the deployable.
				RegisterItem( FindItemByTagMP( arenaItemType_t::WEAPON, 18, true ) );
			}
		}
	}

	constexpr void RegisterSiegeClass( int weapons, int holdables ) {
		if ( !academy ) {
			return;
		}
		for ( const arenaItemDef_t &item : arenaItems ) {
			const int mask = item.type == arenaItemType_t::WEAPON	  ? weapons
							 : item.type == arenaItemType_t::HOLDABLE ? holdables
																	  : 0;
			if ( mask && item.index[ 1 ] && ( mask & ( 1 << item.tag[ 1 ] ) ) ) {
				RegisterItem( &item );
			}
		}
	}
};
}
