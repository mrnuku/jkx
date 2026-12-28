// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/Jump.h"

static_assert( jkx::JumpAscentMP( false, 0, false, true ) );
static_assert( !jkx::JumpAscentMP( false, 0.5f, false, true ) );
static_assert( jkx::JumpAscentMP( true, 0.5f, false, true ) );
static_assert( !jkx::JumpAscentMP( true, 0, true, true ) );
static_assert( !jkx::JumpAscentMP( false, 0, false, false ) );

// Native feet at -24 mean an untracked departure in Outcast.
// Academy reserves a nonzero reference for that same takeoff.
static_assert( jkx::JumpLandingMP( 93, false, false, false, false, -24, -24, 3 ) == 93 );
static_assert( jkx::JumpLandingMP( 93, false, false, false, false, -24.1f, -24, 3 ) == 8 );
static_assert( jkx::JumpLandingMP( 93, false, false, false, false, 0, 0, 3 ) == 8 );
static_assert( jkx::JumpLandingMP( 93, false, false, false, false, 0, -100, 2 ) == 65 );
static_assert( jkx::JumpLandingMP( 93, false, false, false, false, 0, -100, 1 ) == 93 );
static_assert( jkx::JumpLandingMP( 180, true, true, false, true, -24, 0, 0 ) == 60 );
static_assert( jkx::JumpLandingMP( 180, false, false, true, false, -24, 0, 0 ) == 45 );
static_assert( jkx::JumpLandingMP( 700, true, false, false, false, -24, 0, 0 ) == 600 );
static_assert( jkx::JumpDamageMP( 44, false, false, false ) == 0 );
static_assert( jkx::JumpDamageMP( 45, false, true, true ) == 7 );
static_assert( jkx::JumpDamageMP( 14, true, true, false ) == 0 );
static_assert( jkx::JumpDamageMP( 15, true, true, false ) == 15 );
static_assert( jkx::JumpDamageMP( 60, true, false, true ) == 9 );
static_assert( jkx::JumpDamageMP( 61, true, false, true ) == 61 );
