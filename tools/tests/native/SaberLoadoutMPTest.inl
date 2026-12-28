// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/SaberLoadout.h"

static_assert( jkx::SaberColorMP( 5, false, 0, false ) == 5 );
static_assert( jkx::SaberColorMP( 3, true, 0, false ) == 0 );
static_assert( jkx::SaberColorMP( 1, true, 4, false ) == 4 );
static_assert( jkx::SaberColorMP( 2, true, -1, false ) == 2 );
static_assert( jkx::SaberColorMP( 6, false, -1, false ) == 4 );
static_assert( jkx::SaberColorMP( 3, true, 0, true ) == 3 );
static_assert( jkx::SaberColorMP( 3, true, 4, true, 0 ) == 0 );
static_assert( jkx::SaberColorMP( 3, true, 0, true, 5 ) == 5 );
static_assert( jkx::SaberPairStyleJK3MP( 1, 0 ) == 0 );
static_assert( jkx::SaberPairStyleJK3MP( 10, 4 ) == 6 );
static_assert( jkx::SaberPairStyleJK3MP( 11, 0 ) == 7 );
static_assert( jkx::ClassSaberStyleJK3MP( 12, 1, false ) == 2 );
static_assert( jkx::ClassSaberStyleJK3MP( 12, 3, false ) == 3 );
static_assert( jkx::ClassSaberStyleJK3MP( 12, 3, true ) == 2 );
static_assert( jkx::ClassSaberStyleJK3MP( 64, 6, true ) == 6 );
