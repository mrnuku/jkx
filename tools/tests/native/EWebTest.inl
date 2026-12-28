// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/vehicle/EWebPolicy.h"

static_assert( jkx::EWebUseReady( 100, 100, false, false, false ) );
static_assert( !jkx::EWebUseReady( 99, 100, false, false, false ) );
static_assert( !jkx::EWebUseReady( 100, 0, true, false, false ) );
static_assert( !jkx::EWebUseReady( 100, 0, false, true, false ) );
static_assert( !jkx::EWebUseReady( 100, 0, false, false, true ) );
static_assert( jkx::EWebTurn( -5 ) == -4 && jkx::EWebTurn( 2 ) == 2 && jkx::EWebTurn( 5 ) == 4 );
static_assert( !jkx::EWebFireReady( 500, 500, 0 ) );
static_assert( !jkx::EWebFireReady( 600, 500, 600 ) && jkx::EWebFireReady( 601, 500, 600 ) );
// A fall can interrupt a burst or begin with the trigger released.
// Outside the fade the admitted command retains its input masks.
static_assert( !jkx::EWebFireInput( true, true, false ) );
static_assert( jkx::EWebFireInput( true, false, true ) );
static_assert( !jkx::EWebFireInput( false, false, true ) );
static_assert( jkx::EWebFireInput( false, true, false ) );
static_assert( jkx::EWebStrafe( 1, 25 ) == 0 && jkx::EWebStrafe( 2, 25 ) == -1 && jkx::EWebStrafe( 2, -25 ) == 1 );
static_assert( jkx::EWebHealth( -1 ) == 200 && jkx::EWebHealth( 70 ) == 70 );
