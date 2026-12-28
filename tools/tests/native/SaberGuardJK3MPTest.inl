// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/SaberClash.h"

namespace {
using namespace jkx;
static_assert( GuardDistanceJK3MP( SABER_BR, SABER_B ) == 1 );
static_assert( MirrorGuardJK3MP( SABER_TL ) == SABER_TR && MirrorGuardJK3MP( SABER_B ) == SABER_B );
static_assert( RedirectQuadJK3MP( SABER_BR, SABER_BL ) == SABER_R );
static_assert( RedirectQuadJK3MP( SABER_BL, SABER_BR ) == SABER_T );
static_assert( DeflectionFreshJK3MP( 500, 500 ) && !DeflectionFreshJK3MP( 501, 1 ) && !DeflectionFreshJK3MP( 0, -1 ) );
static_assert( CrushGuardJK3MP( 3, 3, 3, false, 5 ) && !CrushGuardJK3MP( 3, 3, 3, false, 4 ) );
static_assert( !CrushGuardJK3MP( 2, 1, 1, false, 10 ) && CrushGuardJK3MP( 2, 1, 1, true, 1 ) );

constexpr bool DisarmFixtureJK3MP( ) {
	int calls = 0;
	return DisarmRollJK3MP( 1, 3,
							[ & ]( int ) {
								return calls++ == 0 ? 7 : 2;
							} ) &&
		   calls == 2 &&
		   !DisarmRollJK3MP( 2, 2,
							 [ & ]( int ) {
								 ++calls;
								 return 0;
							 } ) &&
		   calls == 2;
}

static_assert( DisarmFixtureJK3MP( ) );
}
