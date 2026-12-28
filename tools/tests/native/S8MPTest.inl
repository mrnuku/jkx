// Copyright (C) 2026 JKX
#include "src/game/jkx/jk2mp/SaberThrow.h"
#include "src/game/jkx/mp/SaberActivation.h"

namespace {
static_assert( !jkx::ThrowableJK3MP( 7, true, true, 2, true ) );
static_assert( !jkx::ThrowableJK3MP( 2, false, true, 1, true ) );
static_assert( !jkx::ThrowableJK3MP( 2, false, true, 2, false ) );
static_assert( jkx::ThrowableJK3MP( 2, false, true, 2, true ) );
static_assert( jkx::ThrowableJK3MP( 6, true, false, 1, false ) );
static_assert( jkx::SaberSpinMP( false, true, 513, false, false ) );
static_assert( !jkx::SaberSpinMP( false, true, 512, true, false ) );
static_assert( !jkx::SaberSpinMP( true, true, 600, false, false ) );
static_assert( !jkx::SaberSpinMP( true, true, 600, true, true ) );
static_assert( jkx::SaberSpinMP( true, true, 100, true, false ) );
static_assert( jkx::ThrownKnockdownJK3MP( 3, 2, 10 ) && !jkx::ThrownKnockdownJK3MP( 2, 3, 1 ) );
static_assert( jkx::ThrownKnockdownJK3MP( 2, 2, 4 ) && !jkx::ThrownKnockdownJK3MP( 2, 2, 5 ) );
static_assert( jkx::SmashHiltJK3MP( 0, true ) && !jkx::SmashHiltJK3MP( 10, false ) &&
			   jkx::SmashHiltJK3MP( 11, false ) );
static_assert( jkx::ThrowReachMP( true, true, false, 350, 50, false ) );
static_assert( !jkx::ThrowReachMP( false, true, false, 350, 50, true ) );
static_assert( !jkx::ThrowReachMP( true, true, true, 255, 50, false ) );
static_assert( !jkx::ThrowReachMP( true, true, true, 256, 50, true ) );
static_assert( !jkx::ThrowReachMP( true, false, false, 30, 30, true ) );
static_assert( jkx::ThrowReachMP( true, false, true, 30, 50, true ) );
static_assert( !jkx::RetrieveSaberJK3MP( 3000, 3000, true ) && jkx::RetrieveSaberJK3MP( 3001, 3000, true ) );
static_assert( !jkx::RetrieveSaberJK3MP( 23000, 3000, false ) && jkx::RetrieveSaberJK3MP( 23001, 3000, false ) );

constexpr bool CheckReturnMP( ) {
	jkx::saberThrow_t flight;
	flight.rank		 = 3;
	flight.returning = true;
	if ( flight.SteeringSpeed( 100, true, true, 256 ) != 900 || flight.SteeringSpeed( 100, false, true, 200 ) ||
		 flight.SteeringSpeed( 101, false, true, 128 ) != 800 || flight.SteeringSpeed( 102, true, true, 64 ) != 750 ||
		 flight.SteeringSpeed( 103, true, true, 63 ) != 700 ) {
		return false;
	}
	flight.rank = 2;
	return flight.SteeringSpeed( 104, false, true, 256 ) == 700 && !flight.SteeringSpeed( 154, true, true, 80 ) &&
		   flight.SteeringSpeed( 155, true, true, 63 ) == 500 && flight.SteeringSpeed( 206, true ) == 700;
}

static_assert( CheckReturnMP( ) );
}
