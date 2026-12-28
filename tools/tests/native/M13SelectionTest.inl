// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3sp/script/Loadout.h"

static_assert( jkx::LoadoutWeaponJK3( 1, 4 ) && !jkx::LoadoutWeaponJK3( 6, 3 ) );
static_assert( jkx::LoadoutWeaponJK3( 7, 3 ) && jkx::LoadoutWeaponJK3( 7, 5 ) );
static_assert( !jkx::LoadoutWeaponJK3( 12, 6 ) && !jkx::LoadoutWeaponJK3( 12, 7 ) );
static_assert( jkx::LoadoutWeaponJK3( 13, 7 ) && jkx::LoadoutWeaponJK3( 19, 6 ) );
static_assert( !jkx::LoadoutWeaponJK3( 20, 6 ) && !jkx::LoadoutWeaponJK3( 1, 11 ) );

constexpr bool CampaignSelectionSlots( ) {
	jkx::loadoutJK3_t choices;
	if ( choices.Toggle( 1, 6 ) || !choices.Toggle( 1, 4 ) || !choices.Toggle( 1, 1 ) || choices.Toggle( 1, 0 ) ) {
		return false;
	}
	if ( !choices.Toggle( 1, 4 ) || choices.Slot( 1 ) != 1 || !choices.Toggle( 1, 0 ) || choices.Slot( 0 ) != 0 ) {
		return false;
	}
	if ( choices.Complete( 1, 3 ) || !choices.Toggle( 1, 8 ) || choices.Toggle( 1, 9 ) ||
		 !choices.Complete( 1, 0x103 ) || choices.Complete( 1, 0x303 ) ) {
		return false;
	}
	return choices.Toggle( 1, 8 ) && choices.Toggle( 1, 10 ) && choices.Complete( 1, 0x403 );
}

static_assert( CampaignSelectionSlots( ) );
static_assert( !jkx::loadoutJK3_t{ { 1, 1, 8 } }.Complete( 1, 0x102 ) );
static_assert( !jkx::loadoutJK3_t{ { 1, 7, 8 } }.Complete( 1, 0x182 ) );
static_assert( !jkx::loadoutJK3_t{ { 1, 8, 0 } }.Complete( 1, 0x103 ) );
