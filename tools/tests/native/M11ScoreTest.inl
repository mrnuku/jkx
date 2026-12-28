// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/script/ScoreTiming.h"

// An isolated exit is legal on either side of its authored time. The
// previous iteration's tail is not a candidate after rewind.
static_assert( jkx::PreferScoreExit( 700, 1000, -1 ) );
static_assert( !jkx::PreferScoreExit( 699, 1000, -1 ) );
static_assert( jkx::PreferScoreExit( 1300, 1000, -1 ) );
static_assert( !jkx::PreferScoreExit( 1301, 1000, -1 ) );
static_assert( !jkx::PreferScoreExit( 50, 9980, -1 ) );
static_assert( !jkx::PreferScoreExit( 0, -1, -1 ) );
static_assert( jkx::PreferScoreExit( 1000, 950, 1000 ) );
static_assert( !jkx::PreferScoreExit( 1000, 1000, 950 ) );
static_assert( jkx::PreferScoreExit( 1000, 975, 950 ) );
static_assert( jkx::PreferScoreExit( 1000, 1010, 1050 ) );
static_assert( !jkx::PreferScoreExit( 1000, 950, 950 ) );

static_assert( !jkx::ScoreTail( 2000 ) && jkx::ScoreTail( 1999 ) );
static_assert( jkx::ScoreStartsFull( SCORE_BOSS, SCORE_DEATH ) );
static_assert( jkx::ScoreStartsFull( SCORE_TRANSITION, SCORE_ACTION ) );
static_assert( !jkx::ScoreStartsFull( SCORE_SILENCE, SCORE_ACTION ) );
static_assert( !jkx::ScoreStartsFull( SCORE_ACTION, SCORE_ACTION ) );
static_assert( !jkx::ScoreStartsFull( SCORE_ACTION, SCORE_TRANSITION ) );
static_assert( jkx::ScoreEntryIndex( 1, 0, 0 ) == 0 );
static_assert( jkx::ScoreEntryIndex( 4, 3, 3 ) == 0 );
static_assert( jkx::ScoreEntryIndex( 4, 1, 3 ) == 1 );
