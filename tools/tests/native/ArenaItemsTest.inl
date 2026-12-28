// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/ArenaRespawn.h"
#include "../../../src/game/jkx/mp/Holdable.h"
#include "../../../src/game/jkx/mp/ItemEligibility.h"
#include "../../../src/game/jkx/mp/ItemPrediction.h"
#include "../../../src/game/jkx/entity/HealthPickup.h"

static_assert( jkx::ShieldHullMP( true ) == 8.0f && jkx::ShieldHullMP( false ) == 4.0f );
static_assert( jkx::GenericItemMP( jkx::useJetpackImpulse ) && !jkx::SelectablePickupMP( true, 7 ) );
static_assert( jkx::GenericItemMP( jkx::useHealthDispImpulse ) && !jkx::SelectablePickupMP( true, 8 ) );
static_assert( jkx::GenericItemMP( jkx::useAmmoDispImpulse ) && !jkx::SelectablePickupMP( true, 9 ) );
static_assert( !jkx::ShieldClearMP( 0.9f, false, false ) );
static_assert( jkx::ShieldClearMP( 0.901f, false, false ) );
static_assert( !jkx::ShieldClearMP( 1.0f, true, false ) );
static_assert( !jkx::ShieldClearMP( 1.0f, false, true ) );
static_assert( jkx::ShieldClearMP( 1.0f, false, false ) );
static_assert( !jkx::SeekerActiveMP( 0, 0 ) );
static_assert( jkx::SeekerActiveMP( 30000, jkx::seekerLifetimeMP ) );
static_assert( !jkx::SeekerActiveMP( 30001, jkx::seekerLifetimeMP ) );
static_assert( !jkx::SeekerFireReadyMP( 1500, 30000, 1500 ) );
static_assert( jkx::SeekerFireReadyMP( 1501, 30000, 1500 ) );
static_assert( jkx::SeekerFireReadyMP( 25000, 30000, 24000 ) );
static_assert( !jkx::SeekerFireReadyMP( 25001, 30000, 24000 ) );

constexpr bool CheckArenaItems( bool academy ) {
	bool seen[ 51 ] = {};
	const int last = academy ? 50 : 41;
	int total = 0;
	for ( const jkx::arenaItemDef_t &item : jkx::arenaItems ) {
		const int index = item.index[ academy ];
		if ( !index ) {
			continue;
		}
		if ( index > last || seen[ index ] ) {
			return false;
		}
		seen[ index ] = true;
		++total;
		const int tag = item.tag[ academy ];
		if ( item.type == jkx::arenaItemType_t::WEAPON && item.slot[ academy ] >= 0 &&
			jkx::ArenaWeaponTag( item.slot[ academy ], academy ) != tag ) {
			return false;
		}
		const int expected = item.type == jkx::arenaItemType_t::TEAM && !tag ? last - 1 : index;
		const jkx::arenaItemDef_t *match	= jkx::FindItemByTagMP( item.type, tag, academy );
		if ( !match || match->index[ academy ] != expected ) {
			return false;
		}
	}
	return total == last;
}

static_assert( CheckArenaItems( false ) && CheckArenaItems( true ) );
static_assert( jkx::PredictTouchMP( false, true, true, 80, 64 ) );
static_assert( !jkx::PredictTouchMP( true, true, true, 80, 64 ) );
static_assert( !jkx::PredictTouchMP( false, false, false, 80, 64 ) );
static_assert( !jkx::PredictTouchMP( true, false, true, 80, 80 ) );
constexpr bool CheckPredictedPickup( ) {
	jkx::itemPrediction_t touch = { 1, 80, 80, false, false, false };
	if ( touch.Present( 64, true ) || touch.Present( 80, false ) || !touch.ApplyWeapon( ) ||
		 !touch.Present( 96, true ) || touch.ApplyWeapon( ) || touch.Present( 112, true ) ) {
		return false;
	}
	touch.weaponApplied = false;
	if ( !touch.Pending( 79 ) || !touch.ApplyWeapon( ) || touch.Present( 80, true ) || touch.lastTouch != 112 ||
		 touch.Pending( 80 ) ) {
		return false;
	}
	touch.denied = true;
	touch.weaponApplied = false;
	return !touch.Pending( 64 ) && !touch.ApplyWeapon( ) && !touch.Present( 128, true );
}
static_assert( CheckPredictedPickup( ) );
static_assert( jkx::ExcludeArenaItem( false, 1, 0 ) && !jkx::ExcludeArenaItem( true, 1, 0 ) );
static_assert( jkx::ExcludeArenaItem( true, 0, 2 ) && !jkx::ExcludeArenaItem( false, 0, 2 ) );
static_assert( jkx::CanCarryHoldableMP( 1, false, false ) && !jkx::CanCarryHoldableMP( 1, false, true ) );
static_assert( !jkx::CanCarryHoldableMP( 0, false, false ) && !jkx::CanCarryHoldableMP( 1, true, false ) );

constexpr bool CheckArenaModeItems( bool academy ) {
	using type = jkx::arenaItemType_t;
	const jkx::arenaItemDef_t &shield = *jkx::FindItemByTagMP( type::ARMOR, 2, academy );
	const jkx::arenaItemDef_t &health = *jkx::FindItemByTagMP( type::HEALTH, 0, academy );
	const jkx::arenaItemDef_t &bacta = *jkx::FindItemByTagMP( type::HOLDABLE, 3, academy );
	const jkx::arenaItemDef_t &four = *jkx::FindItemByTagMP( type::HOLDABLE, 4, academy );
	const jkx::arenaItemDef_t &seeker = *jkx::FindItemByTagMP( type::HOLDABLE, 1, academy );
	const jkx::arenaItemDef_t &boon		 = *jkx::FindItemByTagMP( type::POWERUP, 14, academy );
	const jkx::arenaItemDef_t &ysalamiri = *jkx::FindItemByTagMP( type::POWERUP, 15, academy );
	return jkx::InhibitArenaItemForMode( shield, academy, true, false, false ) &&
		   jkx::InhibitArenaItemForMode( health, academy, true, false, false ) &&
		   jkx::InhibitArenaItemForMode( bacta, academy, true, false, false ) &&
		   jkx::InhibitArenaItemForMode( four, academy, true, false, false ) == academy &&
		   !jkx::InhibitArenaItemForMode( seeker, academy, true, false, false ) &&
		   !jkx::InhibitArenaItemForMode( boon, academy, false, false, false ) &&
		   jkx::InhibitArenaItemForMode( boon, academy, false, false, true ) &&
		   !jkx::InhibitArenaItemForMode( ysalamiri, academy, false, false, true ) &&
		   jkx::InhibitArenaItemForMode( ysalamiri, academy, false, true, false ) == academy;
}
static_assert( CheckArenaModeItems( false ) && CheckArenaModeItems( true ) );
static_assert( jkx::FindItemByTagMP( jkx::arenaItemType_t::AMMO, -1, false ) == nullptr );
static_assert( jkx::FindItemByTagMP( jkx::arenaItemType_t::AMMO, -1, true )->index[ 1 ] == 45 );
static_assert( jkx::FindItemByTagMP( jkx::arenaItemType_t::HOLDABLE, 10, true )->index[ 1 ] == 13 );
static_assert( jkx::FindItemByTagMP( jkx::arenaItemType_t::TEAM, 4, false )->index[ 0 ] == 37 );
static_assert( jkx::FindItemByTagMP( jkx::arenaItemType_t::POWERUP, 14, true )->index[ 1 ] == 17 );
static_assert( jkx::FindItemByTagMP( jkx::arenaItemType_t::POWERUP, 4, false ) == nullptr );
static_assert( jkx::FindItemByTagMP( jkx::arenaItemType_t::POWERUP, 4, true ) == nullptr );
// Both cube placeholders have tag zero. The first entry is the red cube in each title.
static_assert( jkx::FindItemByTagMP( jkx::arenaItemType_t::TEAM, 0, false )->index[ 0 ] == 40 );
static_assert( jkx::FindItemByTagMP( jkx::arenaItemType_t::TEAM, 0, true )->index[ 1 ] == 49 );
static_assert( jkx::ArenaWeaponTag( 0, false ) == 3 && jkx::ArenaWeaponTag( 0, true ) == 4 );
static_assert( jkx::ArenaWeaponDisabled( 1 << 1, 12, false ) && !jkx::ArenaWeaponDisabled( 1, -1, false ) );
static_assert( jkx::ArenaPickupQuantity( 14, true ) == 50 && jkx::ArenaPickupQuantity( 14, false ) == 0 );
static_assert( jkx::ArenaComparisonSlot( 0, false ) == 4 && jkx::ArenaComparisonSlot( 0, true ) == 5 );

constexpr int CheckArenaArmor( bool academy, int armor, int maxHealth, int tag ) {
	return jkx::ArenaArmorGain( academy, armor, maxHealth, *jkx::FindItemByTagMP( jkx::arenaItemType_t::ARMOR, tag, academy ) );
}
static_assert( CheckArenaArmor( false, 25, 100, 1 ) == 25 && CheckArenaArmor( true, 85, 100, 1 ) == 15 );
static_assert( CheckArenaArmor( false, 100, 100, 2 ) == 100 && CheckArenaArmor( true, 100, 100, 2 ) == 0 );
static_assert( CheckArenaArmor( true, 99, 100, 2 ) == 100 && CheckArenaArmor( false, 199, 100, 2 ) == 1 );
static_assert( CheckArenaArmor( true, 69, 70, 2 ) == 71 );
static_assert( jkx::ArenaAmmoLimit( 1, 0 ) == 300 && jkx::ArenaAmmoLimit( 13, 0 ) == 300 );
static_assert( jkx::ArenaAmmoLimit( 14, 0 ) == 300 && jkx::ArenaAmmoLimit( 15, 0 ) == 0 );
static_assert( jkx::ArenaAmmoAfterPickup( false, 310, 300, 10, false ) == 300 );
static_assert( jkx::ArenaAmmoAfterPickup( true, 310, 300, 10, false ) == 310 );
static_assert( jkx::ArenaAmmoAfterPickup( true, 290, 300, 100, true ) == 390 );
static_assert( jkx::ArenaAmmoAfterPickup( true, 580, 300, 100, true ) == 600 );
static_assert( jkx::CanGrabForceAmmoMP( 99 ) && !jkx::CanGrabForceAmmoMP( 100 ) );
static_assert( jkx::ArenaAmmoAfterPickup( false, 99, jkx::forceAmmoMaxMP, 100, true ) == 100 );
static_assert( jkx::ArenaAmmoAfterPickup( true, 99, jkx::forceAmmoMaxMP, 100, true ) == 199 );
static_assert( jkx::ArenaAmmoAfterPickup( true, 99, jkx::forceAmmoMaxMP, 110, true ) == 200 );
static_assert( !jkx::CanGrabDroppedWeapon( true, 9, 10, 10 ) );
static_assert( jkx::ArenaAmmoAfterPickup( true, 9, 10, 4, true ) == 13 );
static_assert( jkx::ArenaAmmoAfterPickup( false, 8, 10, -3, false ) == 5 );
static_assert( jkx::ArenaAmmoAfterPickup( true, 8, 10, -9, false ) == 0 );
static_assert( jkx::ArenaAmmoAfterPickup( true, -1, 10, 4, false ) == -1 );
static_assert( jkx::ArenaAmmoAfterPickup( true, 15, 10, -3, false ) == 15 );
static_assert( jkx::CompareEmplacedMP( 4, false ) && jkx::CompareEmplacedMP( 3, true ) );
static_assert( !jkx::CompareEmplacedMP( 4, true ) && !jkx::CompareEmplacedMP( 3, false ) );
static_assert( jkx::ArenaWeaponQuantity( 100, 40, false ) == 60 );
static_assert( jkx::ArenaWeaponQuantity( 100, 40, false, true ) == 100 );
static_assert( jkx::ArenaWeaponQuantity( -1, 40, false, true ) == 0 );
static_assert( jkx::ArenaHealthLimit( 100, 5 ) == 200 && jkx::ArenaHealthLimit( 100, 100 ) == 200 );
static_assert( jkx::HealthPickupAmount( 85, jkx::ArenaHealthLimit( 100, 25 ), 25, 100 ) == 15 );
static_assert( jkx::HealthPickupAmount( 85, jkx::ArenaHealthLimit( 100, 25 ), 25, -5 ) == -5 );

constexpr bool CheckArenaRespawns( bool academy ) {
	const jkx::arenaItemDef_t &gun = *jkx::FindWeaponForSlotMP( 1, academy );
	const jkx::arenaItemDef_t &boon = *jkx::FindItemByTagMP( jkx::arenaItemType_t::POWERUP, 14, academy );
	for ( int i = 9; i <= 11; ++i ) {
		if ( jkx::ArenaRespawnBase( *jkx::FindWeaponForSlotMP( i, academy ), academy, true, 5 ) != 40 ) {
			return false;
		}
	}
	return jkx::ArenaRespawnBase( gun, academy, false, 7 ) == 7 &&
		   jkx::ArenaRespawnBase( gun, academy, true, 7 ) == 30 &&
		   jkx::ArenaRespawnBase( boon, academy, false, 5 ) == 120 &&
		   !jkx::AdaptivePickupMP( boon ) && jkx::AdaptivePickupMP( gun );
}
static_assert( CheckArenaRespawns( false ) && CheckArenaRespawns( true ) );
static_assert( jkx::AdjustRespawnTimeMP( 40, true, 4 ) == 40 );
static_assert( jkx::AdjustRespawnTimeMP( 40, true, 12 ) == 20 );
static_assert( jkx::AdjustRespawnTimeMP( 40, true, 13 ) == 38 );
static_assert( jkx::AdjustRespawnTimeMP( 40, true, 32 ) == 20 );
static_assert( jkx::AdjustRespawnTimeMP( 40, true, 33 ) == 10 );
static_assert( jkx::AdjustRespawnTimeMP( 0, true, 4 ) == 1 );
static_assert( jkx::AdjustRespawnTimeMP( 0, false, 4 ) == 0 );
static_assert( jkx::ArenaRespawnTime( 0, 5, 0, 0 ) == 0 );
static_assert( jkx::ArenaRespawnTime( 20, -1, 8, 0.5f ) == 0 );
static_assert( jkx::ArenaRespawnTime( 20, 0, 0, 0 ) == 20 );
static_assert( jkx::ArenaRespawnTime( 20, 0.5f, 0, 0 ) == 0 );
static_assert( jkx::ArenaRespawnTime( 20, 5.9f, 3, 0.5f ) == 6 );
static_assert( jkx::ArenaRespawnTime( 20, 2, 4, -0.75f ) == 1 );
static_assert( jkx::ArenaTeamIndex( 4, 0 ) == 0 && jkx::ArenaTeamIndex( 4, 1 ) == 3 && jkx::ArenaTeamIndex( 4, 3 ) == 1 );
