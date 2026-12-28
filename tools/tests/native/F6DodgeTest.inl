// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ForceDodge.h"

static_assert( jkx::DodgeAnimMP( jkx::HL_NONE ) == 0 && jkx::DodgeAnimMP( jkx::HL_LEG_RT ) == 0 );
static_assert( jkx::DodgeAnimMP( jkx::HL_HEAD ) == 1 && jkx::DodgeAnimMP( jkx::HL_BACK_RT ) == 1 );
static_assert( jkx::DodgeAnimMP( jkx::HL_CHEST_LT ) == 2 && jkx::DodgeAnimMP( jkx::HL_CHEST_RT ) == 2 );
static_assert( jkx::DodgeAnimMP( jkx::HL_ARM_RT ) == 3 && jkx::DodgeAnimMP( jkx::HL_HAND_LT ) == 4 );
static_assert( jkx::CanDodgeMP( 1, true, false, 3, true, 0, 0 ) );
static_assert( !jkx::CanDodgeMP( 1, true, false, 2, true, 0, 0 ) );
static_assert( !jkx::CanDodgeMP( 1, false, false, 3, true, 3, 100 ) );
static_assert( !jkx::CanDodgeMP( 1, true, true, 3, true, 3, 100 ) );
static_assert( jkx::CanDodgeMP( 2, true, false, 0, false, 1, 50 ) );
static_assert( !jkx::CanDodgeMP( 2, true, false, 0, false, 1, 49 ) );
static_assert( !jkx::CanDodgeMP( 2, true, false, 3, true, 3, 100 ) );

constexpr bool DodgeSpeedOverrideMP( ) {
	int energy = 100;
	int until  = 0;
	return !jkx::DodgeSpeedMP( true, 100, energy, until ) && energy == 100 && !until &&
		   jkx::DodgeSpeedMP( false, 100, energy, until ) && energy == 88 && until == 600;
}

static_assert( DodgeSpeedOverrideMP( ) );
