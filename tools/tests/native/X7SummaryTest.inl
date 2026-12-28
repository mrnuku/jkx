// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/hud/Summary.h"

static_assert( jkx::TeamSummaryMP( true, true, false ) );
static_assert( !jkx::TeamSummaryMP( false, true, false ) );
static_assert( !jkx::TeamSummaryMP( true, true, true ) );
static_assert( !jkx::TeamSummaryMP( true, false, false ) );
static_assert( !jkx::LeaderSummaryMP( false, false, true, false, 1 ) );
static_assert( jkx::LeaderSummaryMP( false, true, true, false, 1 ) );
static_assert( jkx::LeaderSummaryMP( true, false, true, false, 1 ) );
static_assert( !jkx::LeaderSummaryMP( true, true, false, false, 1 ) );
static_assert( !jkx::LeaderSummaryMP( true, true, true, true, 1 ) );
static_assert( !jkx::LeaderSummaryMP( true, true, true, false, 0 ) );
