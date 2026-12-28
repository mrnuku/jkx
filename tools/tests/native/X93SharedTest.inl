// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/ai/GalakPolicy.h"

static_assert( jk2::GalakAimChange( true, true, false, true ) == 2 );
static_assert( jk2::GalakAimChange( true, true, false, false ) == 1 );
static_assert( jk2::GalakAimChange( true, true, true, false ) == 0 );
static_assert( jk2::GalakAimChange( true, false, false, true ) == -1 );
static_assert( jk2::GalakAimChange( false, true, false, false ) == -1 );
static_assert( jk2::GalakAdvance( true, false, true, true, true ) );
static_assert( !jk2::GalakAdvance( true, false, true, true, false ) );
static_assert( !jk2::GalakAdvance( true, true, false, false, true ) );
static_assert( !jk2::GalakAdvance( false, false, false, false, true ) );
static_assert( jk2::GalakReachedGoal( false, false, true, 10000 ) );
static_assert( !jk2::GalakReachedGoal( true, false, true, 10000 ) );
static_assert( jk2::GalakReachedGoal( true, true, false, 10001 ) );
static_assert( !jk2::GalakReachedGoal( false, false, true, 10001 ) );
static_assert( jk2::GalakBlastTag( 9 )[ 5 ] == 'e' && jk2::GalakBlastTag( 10 )[ 5 ] == 'e' );
static_assert( !jk2::GalakFinalExplosion( 4199, 200 ) && jk2::GalakFinalExplosion( 4200, 200 ) );
