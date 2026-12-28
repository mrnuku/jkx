// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3sp/vehicle/RiderWeapon.h"

static_assert( jkx::RiderWeaponDeadlineJK3SP( 100, 400, 16, false ) == 384 );
static_assert( jkx::RiderWeaponDeadlineJK3SP( 100, 400, 16, true ) == 400 );
static_assert( jkx::RiderWeaponDeadlineJK3SP( 100, 103, 16, false ) == 100 );
static_assert( jkx::RiderWeaponDeadlineJK3SP( 100, 0, 16, false ) == 0 );

constexpr bool RiderChangeTestJK3SP( ) {
	jkx::weaponSwitch_t change;
	// A live blaster shot blocks the drop until it finishes. Alternate
	// fire reserves the command for the vehicle even after that deadline.
	if ( jkx::RiderSwitchJK3SP( change, 950, 50, 3, 0, 1000, false ) ||
		 jkx::RiderSwitchJK3SP( change, 1000, 50, 3, 0, 1000, true ) ||
		 change.phase != jkx::weaponSwitchPhase_t::Ready ) {
		return false;
	}
	if ( jkx::RiderSwitchJK3SP( change, 1050, 50, 3, 0, 1000, false ) || change.deadline != 1200 ||
		 jkx::RiderSwitchJK3SP( change, 1100, 50, 3, 1, 1000, false ) || change.deadline != 1150 ) {
		return false;
	}
	// Retargeting keeps the original drop. The second decrement also
	// runs on the command that starts the raise.
	if ( !jkx::RiderSwitchJK3SP( change, 1150, 50, 3, 1, 1000, false ) ||
		 change.phase != jkx::weaponSwitchPhase_t::Raise || change.deadline != 1350 ) {
		return false;
	}
	if ( jkx::RiderSwitchJK3SP( change, 1200, 50, 1, 1, 0, true ) || change.deadline != 1350 ||
		 jkx::RiderSwitchJK3SP( change, 1250, 50, 1, 1, 0, false ) || change.deadline != 1300 ) {
		return false;
	}
	return !jkx::RiderSwitchJK3SP( change, 1300, 50, 1, 1, 0, false ) &&
		   change.phase == jkx::weaponSwitchPhase_t::Ready;
}

static_assert( RiderChangeTestJK3SP( ) );
