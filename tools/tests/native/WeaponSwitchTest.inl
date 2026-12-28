// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/weapon/Switch.h"
#include "../../../src/game/jkx/weapon/WeaponPose.h"

static_assert( !jkx::WeaponChangeReady( 999, 1000, false ) );
static_assert( jkx::WeaponChangeReady( 1000, 1000, false ) );
static_assert( jkx::WeaponChangeReady( 999, 0, false ) );
static_assert( jkx::WeaponChangeReady( 999, 1000, true ) );

static constexpr bool CheckWeaponSwitch( ) {
	jkx::weaponSwitch_t state;
	state.Shift( 100 );
	if ( !state.Ready( 0 ) || state.deadline != 0 || state.Due( 0 ) || state.FinishDrop( 0 ) ||
		 state.Begin( 999, 1000, false ) || !state.Begin( 1000, 1000, false ) ) {
		return false;
	}
	if ( state.Begin( 1100, 0, true ) || state.deadline != 1200 || state.Due( 1199 ) || state.FinishDrop( 1199 ) ||
		 !state.Due( 1200 ) || state.Ready( 1200 ) ) {
		return false;
	}
	jkx::weaponSwitch_t restored = state;
	if ( !restored.FinishDrop( 1200 ) || restored.FinishDrop( 1200 ) || restored.deadline != 1450 ) {
		return false;
	}
	restored.Shift( 500 );
	return !restored.Ready( 1949 ) && restored.Ready( 1950 ) && restored.deadline == 0 &&
		   restored.Begin( 1950, 2000, true ) && restored.deadline == 2150;
}

static constexpr bool CheckWeaponRetarget( bool carry ) {
	jkx::weaponSwitch_t state;
	if ( !state.Begin( 1000, 0, false, carry ) || !state.FinishDrop( 1208, carry ) ||
		 state.deadline != ( carry ? 1450 : 1458 ) ) {
		return false;
	}
	jkx::weaponSwitch_t late = state;
	if ( !late.Begin( 1460, 0, false, carry ) || late.deadline != ( carry ? 1650 : 1660 ) ) {
		return false;
	}
	return state.Begin( 1300, 0, false, carry ) && state.deadline == ( carry ? 1650 : 1658 ) &&
		   !state.Begin( 1400, 0, false, carry ) && state.phase == jkx::weaponSwitchPhase_t::Drop;
}

static_assert( CheckWeaponSwitch( ) );
static_assert( CheckWeaponRetarget( true ) );
static_assert( CheckWeaponRetarget( false ) );

// Fixed actions of the original generic, Bryar and baton state callbacks.
// CheckAnimation means only this branch polls the SDK animation clock.
static constexpr bool CheckWeaponPose( ) {
	using namespace jkx;
	using step = weaponPoseStep_t;
	if ( WeaponRaiseStage( false ) != 1 || WeaponRaiseStage( true ) != 2 ||
		 WeaponRaiseStep( 1, false ) != step::CheckAnimation || WeaponRaiseStep( 2, false ) != step::CheckCommand ||
		 WeaponRaiseStep( 1, true ) != step::Lower || WeaponRaiseStep( 2, true ) != step::Lower ) {
		return false;
	}
	// Each row is one SDK stage. Columns are ready, ready with raise
	// requested, dropping, dropping with raise requested, raising, both raises.
	constexpr step expected[ 3 ][ 6 ] = {
		{ step::PutAway, step::PutAway, step::PutAway, step::PutAway, step::Raise, step::Raise },
		{ step::CheckAnimation, step::CheckAnimation, step::Wait, step::Wait, step::Raise, step::Raise },
		{ step::Wait, step::Raise, step::Wait, step::Raise, step::Raise, step::Raise },
	};
	for ( int stage = 0; stage < 3; ++stage ) {
		for ( int column = 0; column < 6; ++column ) {
			if ( WeaponLowerStep( stage, column >= 4, column / 2 == 1, column % 2 != 0 ) !=
				 expected[ stage ][ column ] ) {
				return false;
			}
		}
	}
	return true;
}

static_assert( CheckWeaponPose( ) );
