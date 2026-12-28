// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/WeaponHand.h"

static_assert( !jkx::WeaponHandActiveMP( jkx::handExtend_t::None, 500, 300, false, false ) );
static_assert( jkx::WeaponHandActiveMP( jkx::handExtend_t::Push, 500, 500, false, false ) );
static_assert( !jkx::WeaponHandActiveMP( jkx::handExtend_t::Push, 500, 501, false, false ) );
static_assert( jkx::WeaponHandActiveMP( jkx::handExtend_t::Knockdown, 500, 501, false, false ) );
static_assert( jkx::WeaponHandActiveMP( jkx::handExtend_t::None, 0, 100, true, false ) );
static_assert( jkx::WeaponHandActiveMP( jkx::handExtend_t::None, 0, 100, false, true ) );

constexpr bool CheckArenaHandRelease( bool clearTime ) {
	jkx::weaponHandMP_t hand;
	jkx::weaponSwitch_t change;
	change.Begin( 100, 0, false );
	hand.Hold( 180, change.deadline, false );
	hand.Hold( 780, change.deadline, clearTime );
	hand.Release( change, 980 );
	const int deadline = clearTime ? 1230 : 1350;
	if ( hand.pending || change.phase != jkx::weaponSwitchPhase_t::Raise || change.deadline != deadline ) {
		return false;
	}
	// Replaying a released hand cannot add another raise. A queued switch
	// keeps the unfinished recovery and adds its own drop duration.
	hand.Release( change, 1000 );
	return change.Begin( 1000, 0, false, true ) && change.deadline == deadline + 200;
}

static_assert( CheckArenaHandRelease( false ) );
static_assert( CheckArenaHandRelease( true ) );

constexpr bool CheckArenaHandCorrection( ) {
	jkx::weaponHandMP_t hand;
	hand.Hold( 100, 200, false );
	hand.sequence = 2;
	hand.start	  = 100;
	hand.Reconcile( 1, 0, false );
	if ( !hand.pending ) {
		return false;
	}
	hand.Reconcile( 2, 0, false );
	jkx::weaponSwitch_t change;
	hand.Release( change, 300 );
	return !hand.pending && change.phase == jkx::weaponSwitchPhase_t::Ready;
}

static_assert( CheckArenaHandCorrection( ) );
