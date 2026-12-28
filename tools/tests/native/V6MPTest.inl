// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/vehicle/Fighter.h"

static_assert( jkx::FighterTimingJK3MP( 0, 0, 0 ).dropping == false );
static_assert( !jkx::FighterDroppingJK3( 0, 0 ) && !jkx::FighterDroppingJK3( 0, -1 ) );
static_assert( jkx::FighterDroppingJK3( 1800, 1800 ) && !jkx::FighterDroppingJK3( 1801, 1800 ) );
static_assert( jkx::FighterTimingJK3MP( 1250000, 1250000, 0 ).DropUntil( ) == 1250000 );
static_assert( jkx::FighterTimingJK3MP( 1250000, 1250000, 0 ).Strafe( ) == 0 );
static_assert( jkx::FighterTimingJK3MP( 1250001, 1250000, -2016 ).DropUntil( ) == 0 );
static_assert( jkx::FighterTimingJK3MP( 1250001, 1250000, -2016 ).Strafe( ) == -2016 );
static_assert( jkx::FighterTimingJK3MP( 900, 0, 2050 ).Strafe( ) == 2050 );
static_assert( jkx::FighterInitialGravityJK3MP( true, 600, 800 ) == 0 );
static_assert( jkx::FighterInitialGravityJK3MP( false, 600, 800 ) == 600 );
static_assert( jkx::FighterInitialGravityJK3MP( false, 0, 800 ) == 800 );
static_assert( jkx::FighterSuspendedJK3( 2, false, 0, 0 ) );
static_assert( !jkx::FighterSuspendedJK3( 2, true, 0, 0 ) );
static_assert( !jkx::FighterSuspendedJK3( 2, false, 0.1f, 0 ) );
static_assert( !jkx::FighterThrottleReadyJK3( 0.049f, false, 250, 127, 0 ) );
static_assert( jkx::FighterThrottleReadyJK3( 0.05f, false, 250, 127, 0 ) );
static_assert( !jkx::FighterThrottleReadyJK3( 0.9f, true, 0, 0, -127 ) );
static_assert( jkx::FighterThrottleJK3( 300, 127, 127, 15.5f, 5, 10, 300, 0, 20, true, false ) == 315.5f );

constexpr bool FighterDescentTestMP( ) {
	float z = 25.0f;
	return jkx::FighterDescentJK3( false, false, 0, false, 0, false, true, 100, 300, 0, z ) == 0 &&
		   jkx::FighterDescentJK3( true, false, 0, false, 0, false, true, 100, 300, 0, z ) == 50 &&
		   jkx::FighterDescentJK3( true, true, 4, false, 0, true, false, 0, 300, 0, z ) == 0 && z == 25 &&
		   jkx::FighterDescentJK3( true, true, 5, false, 0, true, false, 0, 300, 0, z ) == -500 && z == 80 &&
		   jkx::FighterDescentJK3( true, true, 6, false, 0, true, false, 0, 300, 0, z ) == 500 && z == -80;
}

static_assert( FighterDescentTestMP( ) );
