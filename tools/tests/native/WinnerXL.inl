// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/DuelReview.h"
#include "../../../src/game/jkx/jk3mp/DuelResult.h"

// Equal scores keep the first ranked client unless Academy vitality breaks the tie.
static_assert( jkx::DuelLoserJK3MP( 4, 1, 7, 7, 0, 0, -1 ) == 4 );
static_assert( jkx::DuelLoserJK3MP( 4, 1, 7, 7, 95, 92, -1 ) == 1 );
static_assert( jkx::DuelLoserJK3MP( 4, 1, 7, 2, 95, 92, 4 ) == 4 );
static_assert( jkx::DuelIdentityMP( 1, 1, 8193, 8193 ) );
static_assert( !jkx::DuelIdentityMP( 1, 1, 8193, 16385 ) );
static_assert( !jkx::DuelIdentityMP( 1, 4, 8196, 8196 ) );
static_assert( !jkx::DuelIdentityMP( 0, 0, 0, 0 ) );
static_assert( jkx::DuelHealthFeedJK3MP( true, false, 1, true ) );
static_assert( !jkx::DuelHealthFeedJK3MP( false, false, 2, true ) );
static_assert( !jkx::DuelHealthFeedJK3MP( true, true, 2, true ) );
static_assert( !jkx::DuelHealthFeedJK3MP( true, false, 0, true ) );
static_assert( !jkx::DuelHealthFeedJK3MP( true, false, 1, false ) );
