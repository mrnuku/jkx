// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/hud/Match.h"
#include "../../../src/game/jkx/mp/ScoreFeedback.h"

static_assert( jkx::BoardSharesRankMP( -2, -2, false, 0 ) );
static_assert( !jkx::BoardSharesRankMP( 0, 0, true, 42 ) );
static_assert( !jkx::BoardSharesRankMP( 0, 0, false, -1 ) );
static_assert( !jkx::BoardSharesRankMP( 2, 1, false, 12 ) );
static_assert( jkx::PlaceSuffixMP( 1 ) == 1 && jkx::PlaceSuffixMP( 2 ) == 2 && jkx::PlaceSuffixMP( 3 ) == 3 );
static_assert( !jkx::PlaceSuffixMP( 11 ) && !jkx::PlaceSuffixMP( 12 ) && !jkx::PlaceSuffixMP( 13 ) );
static_assert( jkx::PlaceSuffixMP( 21 ) == 1 && jkx::PlaceSuffixMP( 32 ) == 2 );
