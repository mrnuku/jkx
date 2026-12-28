// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/hud/SiegeClock.h"

static_assert( jkx::SiegeClockSecondsJK3MP( 9050, 60000, true, 0, -1 ) == 9 );
static_assert( jkx::SiegeClockSecondsJK3MP( 9050, 60000, false, 0, -1 ) == 50 );
static_assert( jkx::SiegeClockSecondsJK3MP( 9050, 40000, true, 40000, -1 ) == 30 );
static_assert( jkx::SiegeClockSecondsJK3MP( -1, 60000, true, 0, -1 ) == 0 );
static_assert( jkx::SiegeClockSecondsJK3MP( 60001, 60000, true, 0, -1 ) == 60 );
static_assert( jkx::SiegeClockSecondsJK3MP( 60001, 60000, false, 0, -1 ) == 0 );
static_assert( jkx::SiegeClockSecondsJK3MP( 20000, 0, false, 0, -1 ) == -1 );
static_assert( jkx::SiegeClockSecondsJK3MP( 20000, 0, false, 0, 4999 ) == 4 );
static_assert( jkx::SiegeClockSecondsJK3MP( 20000, 60000, true, 0, 0 ) == 0 );
