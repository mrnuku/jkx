// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/Objective.h"

static_assert( !jkx::ObjectiveEndsRoundMP( -1, 2, 3 ) );
static_assert( jkx::ObjectiveEndsRoundMP( 0, 2, 3 ) );
static_assert( jkx::ObjectiveEndsRoundMP( 1, 0, 3 ) );
static_assert( jkx::ObjectivePointsMP( false, true, true, false ) == 3 );
static_assert( jkx::ObjectivePointsMP( false, true, true, true ) == 10 );
static_assert( jkx::ObjectivePointsMP( false, true, false, true ) == 5 );
static_assert( jkx::ObjectivePointsMP( true, true, true, false ) == 20 );
static_assert( jkx::ObjectivePointsMP( true, true, true, true ) == 40 );
static_assert( jkx::ObjectivePointsMP( true, true, false, true ) == 10 );
static_assert( jkx::ObjectivePointsMP( true, false, true, true ) == 0 );
static_assert( jkx::ObjectivePointsMP( true, true, false, false ) == 0 );
