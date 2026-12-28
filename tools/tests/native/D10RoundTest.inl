// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/SiegeRound.h"

static_assert( jkx::SiegeTimedSideJK3MP( 0, 0 ) == 0 );
static_assert( jkx::SiegeTimedSideJK3MP( 1200, 0 ) == 1 );
static_assert( jkx::SiegeTimedSideJK3MP( 1800, 1200 ) == 2 );
static_assert( jkx::SiegeLimitJK3MP( 1800, false, 500 ) == 1800000 );
static_assert( jkx::SiegeLimitJK3MP( 1800, true, 500 ) == 500 );
static_assert( jkx::SiegeLimitJK3MP( 0, true, 500 ) == 0 );
static_assert( jkx::SiegeTimeoutWinnerJK3MP( 1, 500, 500 ) == 0 );
static_assert( jkx::SiegeTimeoutWinnerJK3MP( 1, 500, 501 ) == 2 );
static_assert( jkx::SiegeTimeoutWinnerJK3MP( 2, 500, 501 ) == 1 );
static_assert( jkx::SiegeTimeoutWinnerJK3MP( 0, 0, 501 ) == 0 );
static_assert( jkx::SiegeWinningTimeJK3MP( 0 ) == 1 );
static_assert( jkx::SiegeWinningTimeJK3MP( 501 ) == 501 );
static_assert( jkx::SiegeReplayJK3MP( true, 500, false, true ) );
static_assert( !jkx::SiegeReplayJK3MP( true, 500, true, true ) );
static_assert( !jkx::SiegeReplayJK3MP( true, 500, false, false ) );
static_assert( !jkx::SiegeReplayJK3MP( false, 500, false, true ) );
