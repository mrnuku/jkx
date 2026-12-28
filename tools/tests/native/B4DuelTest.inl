// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ai/BotSaber.h"

// Both releases keep backing until the deadline, even outside the initial
// saber check. Academy checks for dangerous spins separately.
static_assert( jkx::BotSaberBackMP( true, 79, 7, 100, 99, 0, false ) );
static_assert( !jkx::BotSaberBackMP( true, 80, 7, 100, 99, 0, false ) );
static_assert( !jkx::BotSaberBackMP( true, 79, 8, 100, 99, 0, false ) );
static_assert( !jkx::BotSaberBackMP( true, 79, 7, 100, 100, 0, false ) );
static_assert( jkx::BotSaberBackMP( false, 105, 10, 100, 200, 101, false ) );
static_assert( !jkx::BotSaberBackMP( false, 105, 10, 100, 200, 100, false ) );
static_assert( jkx::BotSaberBackMP( true, 105, 10, 100, 200, 100, true ) );
static_assert( jkx::BotSaberBackDistanceMP( false, false ) == 64 );
static_assert( jkx::BotSaberBackDistanceMP( true, false ) == 0 );
static_assert( jkx::BotSaberBackDistanceMP( true, true ) == 192 );

static_assert( jkx::BotSaberPauseMP( false, 91, 100, 120, 110, 99, 99 ) );
static_assert( !jkx::BotSaberPauseMP( true, 91, 100, 120, 110, 99, 99 ) );
static_assert( !jkx::BotSaberPauseMP( false, 90, 100, 120, 110, 99, 99 ) );
static_assert( !jkx::BotSaberPauseMP( false, 91, 100, 120, 110, 99, 100 ) );

// Lock presses supersede a blockable-weapon guard, with releases on rolls 5-9.
static_assert( !jkx::BotSaberAttackMP( true, true, 2, false, 0 ) );
static_assert( jkx::BotSaberAttackMP( true, true, 15, false, 0 ) );
static_assert( jkx::BotSaberAttackMP( false, true, 2, true, 4 ) );
static_assert( !jkx::BotSaberAttackMP( true, false, 2, true, 5 ) );
