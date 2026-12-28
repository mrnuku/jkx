// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/hud/Team.h"

static_assert( jkx::overlayRowsMP == 8 );
static_assert( jkx::ShowTeamOverlayMP( 1, false, true ) );
static_assert( !jkx::ShowTeamOverlayMP( 1, false, false ) && !jkx::ShowTeamOverlayMP( 1, true, true ) );
static_assert( !jkx::ShowTeamOverlayMP( 2, false, true ) && !jkx::ShowTeamOverlayMP( 0, false, true ) );
static_assert( jkx::TeamColumnLimitMP( false, false ) == 12 && jkx::TeamColumnLimitMP( true, false ) == 32 );
static_assert( jkx::TeamColumnLimitMP( false, true ) == 16 && jkx::TeamColumnLimitMP( true, true ) == 64 );
static_assert( jkx::TeamOverlayColumnsMP( 12, 16 ) == 39 && jkx::TeamOverlayColumnsMP( 12, 0 ) == 23 );
