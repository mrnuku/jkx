// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/SiegeLoadout.h"

// A bad live class request cannot invoke the first-class spawn fallback.
static_assert( jkx::SiegeRequestedSideJK3MP( 0, 0 ) == 0 );
static_assert( jkx::SiegeRequestedSideJK3MP( 2, 1 ) == 1 );
static_assert( jkx::SiegeRequestedSideJK3MP( 0, 4 ) == 2 );
static_assert( jkx::SiegeClassSlot( 6, 0, false ) == 1 );
static_assert( jkx::SiegeClassSlot( 6, 4, true ) == 0 );
static_assert( jkx::SiegeClassDeathJK3MP( false, false, 1 ) );
static_assert( !jkx::SiegeClassDeathJK3MP( true, false, 100 ) );
static_assert( !jkx::SiegeClassDeathJK3MP( false, true, 100 ) );
static_assert( !jkx::SiegeClassDeathJK3MP( false, false, 0 ) );
