// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3sp/force/Reserve.h"

static_assert( jkx::ForceMaximumJK3( 0 ) == 100 );
static_assert( jkx::ForceMaximumJK3( 50 ) == 50 && jkx::ForceMaximumJK3( 200 ) == 200 );
static_assert( jkx::ForceRegenIntervalJK3( 0, false ) == 100 );
static_assert( jkx::ForceRegenIntervalJK3( 150, true ) == 300 );
static_assert( jkx::ForceRegenIntervalJK3( 50, false ) == 50 );
static_assert( jkx::ForceRegenBalanceJK3( 39, 50, 0 ) == 40 );
static_assert( jkx::ForceRegenBalanceJK3( 196, 200, 2 ) == 198 );
static_assert( jkx::ForceRegenBalanceJK3( 199, 200, 2 ) == 200 );
static_assert( jkx::ForceRegenBalanceJK3( 125, 90, 2 ) == 125 );
