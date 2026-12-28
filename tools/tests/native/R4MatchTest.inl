// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ScoreRows.h"

// Both finalists now watch the review from spectator cameras. Keep team
// order and a solo leader's perfect score, but leave observers unranked.
static_assert( !jkx::ScoreSpectatorMP( true, true, true ) );
static_assert( jkx::ScoreGroupMP( false, jkx::ScoreSpectatorMP( true, true, true ), 1, 1 ) == 0 );
static_assert( jkx::ScoreGroupMP( false, jkx::ScoreSpectatorMP( true, true, true ), 0, 1 ) == 1 );
static_assert( jkx::PerfectScoreMP( 0, false, 0, 0, !jkx::ScoreSpectatorMP( true, true, true ) ) );
static_assert( jkx::ScoreGroupMP( false, jkx::ScoreSpectatorMP( true, false, true ), -1, 1 ) == 2 );
static_assert( jkx::ScoreSpectatorMP( true, false, false ) );
static_assert( !jkx::ScoreSpectatorMP( false, false, false ) );
static_assert( jkx::ScoreSpectatorMP( false, false, true ) );

// PW_PULL shares its bit with Outcast haste. An expired pull must not
// reappear when Grip alone keeps PW_DISINT_4 active.
static_assert( jkx::ScoreForceEffectsMP( true, 0, 0, false, 0, 0 ) == 0 );
static_assert( jkx::ScoreForceEffectsMP( false, 1000, 1000, true, 0, 0 ) == 0x200 );
static_assert( jkx::ScoreForceEffectsMP( true, 1000, 1000, true, 0, 0 ) == 0x208 );
static_assert( jkx::ScoreForceEffectsMP( true, 1001, 1000, true, 0, 0 ) == 0 );
static_assert( jkx::ScoreForceEffectsMP( true, 1001, 1000, true, 1001, 0 ) == 0x200 );
static_assert( jkx::ScoreForceEffectsMP( false, 1001, 0, false, 1001, 0 ) == 0x200 );
static_assert( jkx::ScoreForceEffectsMP( true, 1002, 0, false, 1001, 0 ) == 0 );

// Only the first 100 ms of a 300 ms dodge carry PW_SPEEDBURST.
static_assert( jkx::ScoreForceEffectsMP( false, 999, 0, false, 0, 1300 ) == 0 );
static_assert( jkx::ScoreForceEffectsMP( false, 1000, 0, false, 0, 1300 ) == 0x100 );
static_assert( jkx::ScoreForceEffectsMP( true, 1100, 0, false, 0, 1300 ) == 0x100 );
static_assert( jkx::ScoreForceEffectsMP( true, 1101, 0, false, 0, 1300 ) == 0 );
