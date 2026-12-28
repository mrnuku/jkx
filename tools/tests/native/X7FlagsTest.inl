// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/hud/Flags.h"

// Following the other team inverts both indicator meanings. The
// unchanged taken flag moves to the first position after a drop.
static_assert( jkx::FlagPossessionMP( true, false, true ).haveEnemy );
static_assert( !jkx::FlagPossessionMP( true, false, true ).lostOwn );
static_assert( !jkx::FlagPossessionMP( false, false, true ).haveEnemy );
static_assert( jkx::FlagPossessionMP( false, false, true ).lostOwn );
static_assert( jkx::FlagPossessionMP( false, true, true ).haveEnemy );
static_assert( jkx::FlagPossessionMP( false, true, true ).lostOwn );
static_assert( !jkx::FlagPossessionMP( true, false, false ).haveEnemy );
static_assert( !jkx::FlagPossessionMP( true, false, false ).lostOwn );
static_assert( jkx::FlagStatusMP( true, false, true, jkx::FlagPossessionMP( false, false, true ).haveEnemy ).y == 288 );
static_assert( jkx::FlagStatusMP( false, false, true, jkx::FlagPossessionMP( false, true, true ).haveEnemy ).x == 36 );

static_assert( jkx::FlagReturnTextMP( false, true, false ) );
static_assert( jkx::FlagReturnTextMP( true, true, false ) );
static_assert( jkx::FlagReturnTextMP( false, false, false ) );
static_assert( !jkx::FlagReturnTextMP( true, false, false ) );
static_assert( !jkx::FlagReturnTextMP( false, false, true ) );
static_assert( !jkx::FlagReturnTextMP( true, false, true ) );
