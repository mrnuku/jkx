// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/hud/Match.h"
#include "src/game/jkx/mp/hud/Team.h"

static_assert( jkx::BoardLeadingRowsMP( 11, 8, 19 ) == 11 );
static_assert( jkx::BoardLeadingRowsMP( 11, 9, 19 ) == 10 );
static_assert( jkx::BoardLeadingRowsMP( 21, 3, 19 ) == 16 );
static_assert( jkx::BoardLeadingRowsMP( 20, 0, 19 ) == 19 );
static_assert( jkx::BoardLeadingRowsMP( 6, 20, 19 ) == 6 );

static_assert( !jkx::ShowDuelHealthJK3MP( 0, true, true, false, true ) );
static_assert( jkx::ShowDuelHealthJK3MP( 1, true, true, false, true ) );
static_assert( !jkx::ShowDuelHealthJK3MP( 1, false, true, false, true ) );
static_assert( jkx::ShowDuelHealthJK3MP( 2, false, true, false, true ) );
static_assert( !jkx::ShowDuelHealthJK3MP( 2, false, true, false, false ) );
static_assert( !jkx::ShowDuelHealthJK3MP( 2, true, true, true, true ) );
static_assert( !jkx::ShowDuelHealthJK3MP( 2, false, false, false, true ) );
static_assert( jkx::DuelHealthRatioJK3MP( -2 ) == 0 && jkx::DuelHealthRatioJK3MP( 125 ) == 1 );
static_assert( jkx::DuelHealthRatioJK3MP( 50 ) == .5f );

static_assert( jkx::TeamPowerMaskMP( 7, false, true, true, false ) == 1 );
static_assert( jkx::TeamPowerMaskMP( 7, false, true, false, false ) == 0 );
static_assert( jkx::TeamPowerMaskMP( 5, true, true, false, true ) == 6 );
static_assert( jkx::TeamPowerMaskMP( 5, true, false, false, false ) == 5 );
