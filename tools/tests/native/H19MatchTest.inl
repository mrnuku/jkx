// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/hud/Match.h"

static_assert( jkx::BoardHeightMP( 12 ) == 25 && jkx::BoardCapacityMP( 12 ) == 12 );
static_assert( jkx::BoardHeightMP( 13 ) == 15 && jkx::BoardCapacityMP( 13 ) == 19 );
static_assert( jkx::BoardIndexMP( 19, 0, 19, 21 ) == 21 );
static_assert( jkx::BoardIndexMP( 19, 3, 19, 1 ) == 1 );
static_assert( jkx::BoardIndexMP( 18, 3, 19, 20 ) == 21 );
static_assert( jkx::ShowBoardMP( false, false, false, false, false ) );
static_assert( !jkx::ShowBoardMP( false, false, false, true, false ) );
static_assert( !jkx::ShowBoardMP( false, false, false, false, true ) );
static_assert( jkx::ShowBoardMP( true, false, false, true, true ) );
static_assert( jkx::ShowBoardMP( false, true, true, true, false ) );
static_assert( jkx::WarmupScaleMP( 1 ) == 1.25f && jkx::WarmupScaleMP( 4 ) == .9f );
static_assert( jkx::DuelOpponentMP( 0, 0, 4 ) == 4 && jkx::DuelOpponentMP( 4, 0, 4 ) == 0 );
static_assert( jkx::DuelOpponentMP( 3, 0, 4 ) == -1 );
