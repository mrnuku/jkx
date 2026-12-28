// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3/vehicle/Fighter.h"

namespace {
constexpr bool FighterSamplesXL( bool arena, float halfHeight, int middle, int top ) {
	for ( int level = 0; level <= 3; ++level ) {
		int		  probes	= 0;
		const int samples[] = { -23, middle, top };
		const int actual	= jkx::FighterWaterLevelJK3( arena, halfHeight, [ & ]( int height ) {
			return height == samples[ probes ] && probes++ < level;
		} );
		if ( actual != level || probes != ( level < 3 ? level + 1 : 3 ) ) {
			return false;
		}
	}
	return true;
}

static_assert( FighterSamplesXL( false, 64, 18, 60 ) );		 // X-wing
static_assert( FighterSamplesXL( false, 161.5f, 66, 157 ) ); // YT-1300
static_assert( FighterSamplesXL( true, 64, 6, 36 ) );
static_assert( FighterSamplesXL( true, 150, 6, 36 ) );
static_assert( jkx::FighterFrictionJK3( false, 200, 1, 0.125f, false, 2 ) == 0.5f );
static_assert( jkx::FighterFrictionJK3( true, 200, 1, 0.125f, true, 0 ) == 1 );
static_assert( jkx::FighterFrictionJK3( true, 200, 1, 0.125f, true, 1 ) == 0.125f );
static_assert( jkx::FighterFrictionJK3( true, 200, 1, 0.125f, false, 3 ) == 0 );
static_assert( jkx::FighterFrictionJK3( true, 200, 1, 0.125f, false, 0, true ) == 1 );
static_assert( jkx::FighterFrictionJK3( true, 200, 1, 0.125f, false, 2, true ) == 0.75f );
static_assert( jkx::FighterFrictionJK3( false, 200, 1, 0.125f, false, 2, true ) == 0.75f );
static_assert( jkx::FighterFrictionJK3( false, 50, 1, 0.125f, false, 0, true ) == 1 );
static_assert( jkx::FighterFrictionJK3( false, 50, 1, 0.125f, false, 0, false ) == 0.5f );
static_assert( jkx::FighterTurnRollJK3( 4, -15, 1, 10, -1 ) == 4 );
static_assert( jkx::FighterTurnRollJK3( -4, 15, 1, 10, 2000 ) == -4 );
static_assert( jkx::FighterTurnRollJK3( 4, -15, 1, 10, 0 ) == 10 );
static_assert( jkx::FighterTurnRollJK3( -4, 15, 1, 10, 0 ) == -10 );
static_assert( jkx::FighterTurnRollJK3( 4, -15, 1, -1, 0 ) == jkx::FighterDecrementJK3( 0.93f, 2, 12 ) );
}
