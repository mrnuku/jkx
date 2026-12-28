// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/vehicle/WalkerDriver.h"

static_assert( jkx::WalkerBarrelSP( false, false ) == 1 && jkx::WalkerBarrelSP( false, true ) == 2 );
static_assert( jkx::WalkerBarrelSP( true, false ) == 3 && jkx::WalkerBarrelSP( true, true ) == 4 );
static_assert( jkx::WalkerRefireSP( false, false, -1 ) == 200 && jkx::WalkerRefireSP( false, true, -1 ) == 150 );
static_assert( jkx::WalkerRefireSP( true, false, -1 ) == 400 && jkx::WalkerRefireSP( true, true, -1 ) == 1000 );
static_assert( jkx::WalkerRefireSP( true, true, 747 ) == 747 && jkx::WalkerRefireSP( false, true, 0 ) == 0 );

static_assert( jkx::WalkerShotTimeSP( 150, 0.75f, false, true, false, false ) == 112 );
static_assert( jkx::WalkerShotTimeSP( 150, 0.75f, false, true, false, true ) == 150 );
static_assert( jkx::WalkerShotTimeSP( 150, 0.75f, true, false, true, true ) == 112 );
static_assert( jkx::WalkerShotTimeSP( 150, 0.75f, true, false, false, false ) == 150 );

constexpr bool WalkerSwitchTimingTest( bool academy ) {
	jkx::weaponSwitch_t change;
	bool				side = false;
	if ( jkx::WalkerBankReadySP( change, side, true, 499, 500, academy ) ||
		 change.phase != jkx::weaponSwitchPhase_t::Ready ) {
		return false;
	}
	if ( jkx::WalkerBankReadySP( change, side, true, 500, 500, academy ) || side || change.deadline != 700 ) {
		return false;
	}
	if ( jkx::WalkerBankReadySP( change, side, true, 708, 500, academy ) || !side ) {
		return false;
	}
	const int raised = academy ? 958 : 950;
	if ( jkx::WalkerBankReadySP( change, side, true, raised - 1, 500, academy ) ||
		 jkx::WalkerBankReadySP( change, side, true, raised, 500, academy ) ||
		 !jkx::WalkerBankReadySP( change, side, true, raised + 1, 500, academy ) ) {
		return false;
	}
	// Toggle back before dropping finishes. The selection at the deadline wins.
	return !jkx::WalkerBankReadySP( change, side, false, 1000, 500, academy ) &&
		   !jkx::WalkerBankReadySP( change, side, true, 1200, 500, academy ) && side &&
		   !jkx::WalkerBankReadySP( change, side, true, 1450, 500, academy ) &&
		   jkx::WalkerBankReadySP( change, side, true, 1451, 500, academy );
}

static_assert( WalkerSwitchTimingTest( false ) && WalkerSwitchTimingTest( true ) );
