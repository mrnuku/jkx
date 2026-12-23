#include "src/game/jkx/mp/ScoreRows.h"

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
