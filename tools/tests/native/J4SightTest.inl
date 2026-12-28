// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/ForceDodge.h"

static_assert( jkx::DodgeWeaponBusyMP( 100, 101, 0, 0 ) );
static_assert( jkx::DodgeWeaponBusyMP( 100, 0, 101, 0 ) );
static_assert( jkx::DodgeWeaponBusyMP( 100, 0, 0, 101 ) );
static_assert( !jkx::DodgeWeaponBusyMP( 100, 100, 100, 100 ) );
static_assert( !jkx::CanDodgeMP( 1, true, jkx::DodgeWeaponBusyMP( 100, 0, 101, 0 ), 3, true, 0, 0 ) );
static_assert( jkx::CanDodgeMP( 1, true, jkx::DodgeWeaponBusyMP( 101, 0, 101, 0 ), 3, true, 0, 0 ) );
static_assert( !jkx::CanDodgeMP( 2, true, jkx::DodgeWeaponBusyMP( 100, 0, 0, 101 ), 0, false, 3, 100 ) );

// Rifle impacts use the positional region, including Raven's center-chest
// fallthrough to HL_NONE. Academy concussion always passes HL_NONE directly.
constexpr bool RifleDodgeRegionsMP( jkx::gameVariant_t variant ) {
	return jkx::DodgeAnimMP( jkx::PositionalHitLocation( variant, 1, 0, 0 ) ) == 1 &&
		   jkx::DodgeAnimMP( jkx::PositionalHitLocation( variant, 0.35f, 0.93675f, 0 ) ) == 0 &&
		   jkx::DodgeAnimMP( jkx::PositionalHitLocation( variant, 0.6f, 0.8f, 0 ) ) == 4 &&
		   jkx::DodgeAnimMP( jkx::PositionalHitLocation( variant, 0.6f, -0.8f, 0 ) ) == 1 &&
		   jkx::DodgeAnimMP( jkx::PositionalHitLocation( variant, -1, 0, 0 ) ) == 0;
}

static_assert( RifleDodgeRegionsMP( jkx::gameVariant_t::JK2MP ) );
static_assert( RifleDodgeRegionsMP( jkx::gameVariant_t::JK3MP ) );
