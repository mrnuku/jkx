// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3sp/vehicle/RiderWeapon.h"
#include "src/game/jkx/mp/WeaponHand.h"
#include "src/game/jkx/sp/WeaponSelection.h"

static_assert( jkx::RiderRequestJK3SP( jkx::weapon_t::WP_THERMAL, false ) );
static_assert( !jkx::RiderRequestJK3SP( jkx::weapon_t::WP_THERMAL, true ) );
static_assert( !jkx::RiderRequestJK3SP( jkx::weapon_t::WP_TRIP_MINE, false ) );
static_assert( jkx::RiderRequestJK3SP( jkx::weapon_t::WP_NONE, true ) );
static_assert( jkx::CycleRiderWeaponJK3( 3, true ) == 0 );

static_assert( [] {
	jkx::weaponSwitch_t change;
	jkx::weaponHandMP_t hand;
	hand.Hold( 100, 160, false );
	hand.Hold( 150, 160, false );
	if ( !hand.pending || hand.remaining != 60 ) {
		return false;
	}
	// The pending hand can raise only after dismount.
	hand.Release( change, 300 );
	return !hand.pending && !change.Ready( 609 ) && change.Ready( 610 );
}( ) );
