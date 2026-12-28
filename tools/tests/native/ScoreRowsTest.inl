// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ScoreRows.h"

static_assert( !jkx::RequestScoreRowsMP( true, false, 2100, 100 ) );
static_assert( jkx::RequestScoreRowsMP( true, false, 2101, 100 ) );
static_assert( !jkx::RequestScoreRowsMP( true, true, 2101, 100 ) );
static_assert( !jkx::RequestScoreRowsMP( false, false, 2101, 100 ) );
static_assert( jkx::RequestScoreRowsMP( true, false, 1, 5000 ) );
static_assert( jkx::ScorePingMP( false, 10 ) == -1 );
static_assert( jkx::ScorePingMP( true, 1023 ) == 999 );
static_assert( jkx::ScorePingMP( true, -1 ) == 0 );
static_assert( jkx::ScoreAccuracyMP( 11, 0 ) == 0 );
static_assert( jkx::ScoreAccuracyMP( 2, 3 ) == 66 );
static_assert( jkx::ScoreAccuracyMP( 4, 3 ) == 133 );
static_assert( jkx::ScoreGroupMP( true, true, -1, 0 ) == 3 );
static_assert( jkx::ScoreGroupMP( false, true, 1, 1 ) == 2 );
static_assert( jkx::ScoreGroupMP( false, false, 0, 1 ) == 1 );
static_assert( jkx::ScoreGroupMP( false, false, 1, 1 ) == 0 );
static_assert( jkx::PerfectScoreMP( 0, true, 3, 1, false ) );
static_assert( !jkx::PerfectScoreMP( 0, true, 2, 2, true ) );
static_assert( !jkx::PerfectScoreMP( 1, false, 0, 0, true ) );
static_assert( !jkx::PerfectScoreMP( 0, false, 0, 0, false ) );
static_assert( jkx::PerfectScoreMP( 0, false, 0, 0, true ) );
static_assert( jkx::ScorePowerupsMP( true, false, true, false, true, false ) == 0x5400 );
static_assert( jkx::ScorePowerupsMP( false, true, false, true, false, true ) == 0xa800 );
