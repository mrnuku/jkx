// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/DeathDrops.h"

static_assert( !jkx::ReturnFlagOnDeath( jkx::gameVariant_t::JK2SP, true, true, true ) );
static_assert( !jkx::ReturnFlagOnDeath( jkx::gameVariant_t::JK3SP, true, true, true ) );
static_assert( !jkx::ReturnFlagOnDeath( jkx::gameVariant_t::NONE, true, true, true ) );
static_assert( !jkx::ReturnFlagOnDeath( jkx::gameVariant_t::JK2MP, false, false, false ) );
static_assert( !jkx::ReturnFlagOnDeath( jkx::gameVariant_t::JK3MP, false, false, false ) );
static_assert( jkx::ReturnFlagOnDeath( jkx::gameVariant_t::JK2MP, true, false, false ) );
static_assert( jkx::ReturnFlagOnDeath( jkx::gameVariant_t::JK3MP, true, false, false ) );
static_assert( jkx::ReturnFlagOnDeath( jkx::gameVariant_t::JK3MP, false, true, false ) );
static_assert( jkx::ReturnFlagOnDeath( jkx::gameVariant_t::JK2MP, false, false, true ) );

static_assert( jkx::DeathDropSlot( 0, 3, true, 1 << 3 ) == 3 );
static_assert( jkx::DeathDropSlot( 0, 3, true, 1 ) == 0 );
static_assert( jkx::DeathDropSlot( 0, 3, false, 1 << 3 ) == 0 );
static_assert( jkx::DeathDropSlot( 0, -1, true, 1 ) == 0 );
static_assert( jkx::DeathDropSlot( 2, 1, true, 3 ) == 0 );
static_assert( jkx::DeathDropSlot( 1, 2, true, 6 ) == 1 );
static_assert( jkx::DeathDropSlot( 12, 12, false, 1 << 12 ) == 0 );
static_assert( jkx::ArenaPickupQuantity( 1 ) == 100 && jkx::ArenaPickupQuantity( 9 ) == 4 && jkx::ArenaPickupQuantity( 11 ) == 3 );
static_assert( jkx::DeathPowerupSeconds( 9999, 1000, true ) == 0 );
static_assert( jkx::DeathPowerupSeconds( 9999, 1000, false ) == 8 );
static_assert( jkx::DeathPowerupSeconds( 1001, 1000, false ) == 1 );
static_assert( jkx::DeathPowerupSeconds( 1000, 1000, false ) == 0 );
static_assert( jkx::CanGrabDroppedWeapon( false, 9, 10, 10 ) );
static_assert( !jkx::CanGrabDroppedWeapon( true, 9, 10, 10 ) );
static_assert( jkx::CanGrabDroppedWeapon( true, 11, 9, 10 ) );
static_assert( jkx::CanGrabDroppedWeapon( true, 8, 25, 25 ) );
