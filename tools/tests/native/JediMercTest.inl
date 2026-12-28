// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/JediMerc.h"
#include "src/game/jkx/mp/DeathDrops.h"

static_assert( !jkx::CountsAsForcePowerJK3MP( jkx::forceLoadout_t::Levitation, 1 ) );
static_assert( jkx::CountsAsForcePowerJK3MP( jkx::forceLoadout_t::Levitation, 2 ) );
static_assert( jkx::CountsAsForcePowerJK3MP( jkx::forceLoadout_t::Heal, 1 ) );
static_assert( jkx::ForceTeamJK3MP( 0, true ) == 0 );
static_assert( jkx::ForceTeamJK3MP( 1, false ) == 0 );
static_assert( jkx::MercWeaponsJK3MP( 0 ) == 0x1013 );
static_assert( jkx::MercWeaponsJK3MP( 0xb0 ) == 0x1000 );
static_assert( jkx::JediMercPickupJK3MP( true, jkx::arenaItemType_t::HOLDABLE, 1 ) );
static_assert( !jkx::JediMercPickupJK3MP( false, jkx::arenaItemType_t::WEAPON, 3 ) );
static_assert( !jkx::JediMercPickupJK3MP( true, jkx::arenaItemType_t::POWERUP, 15 ) );
static_assert( jkx::JediMercPickupJK3MP( false, jkx::arenaItemType_t::POWERUP, 15 ) );
static_assert( jkx::JediMercPickupJK3MP( true, jkx::arenaItemType_t::ARMOR, 0 ) );
static_assert( !jkx::JediMercPickupJK3MP( true, jkx::arenaItemType_t::HEALTH, 0 ) );

// Tossed weapons retain their item tag and the class gate of a placed gun.
static_assert( [] {
	for ( int slot = 0; slot <= 15; ++slot ) {
		if ( !jkx::TossQuantity( slot, true ) ) {
			continue;
		}
		const int tag = jkx::ArenaWeaponTag( slot, true );
		if ( !tag || jkx::JediMercPickupJK3MP( true, jkx::arenaItemType_t::WEAPON, tag ) ||
			 !jkx::JediMercPickupJK3MP( false, jkx::arenaItemType_t::WEAPON, tag ) ) {
			return false;
		}
	}
	return true;
}( ) );
