// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/hud/Team.h"
#include "../../../src/game/jkx/mp/hud/Match.h"
#include "../../../src/game/jkx/mp/hud/Health.h"

static_assert( jkx::StationBarJK3MP( true, true, false, true ) );
static_assert( jkx::StationBarJK3MP( true, false, true, false ) );
static_assert( !jkx::StationBarJK3MP( true, false, true, true ) );
static_assert( !jkx::StationBarJK3MP( true, false, false, false ) );
static_assert( !jkx::StationBarJK3MP( false, true, false, false ) );

// A fresh report allows timed gear outside the snapshot. Death or expiry
// removes it and the CTF channel always wins over old flag ownership.
static_assert( jkx::TeamPowerMaskMP( 63, false, false, false, false, true ) == 60 );
static_assert( jkx::TeamPowerMaskMP( 63, false, true, false, true, true ) == 62 );
static_assert( jkx::TeamPowerMaskMP( 63, false, true, false, true, false ) == 2 );
static_assert( jkx::TeamPowerMaskMP( 3, false, true, false, false, true ) == 0 );

static_assert( !jkx::BoardBreakMP( 0, 12, -2, 1 ) && !jkx::BoardBreakMP( 5, 12, 1, 1 ) );
static_assert( jkx::BoardBreakMP( 10, 19, 1, 0 ) && jkx::BoardBreakMP( 19, 19, 0, 0 ) );
static_assert( jkx::BoardClassSlotJK3MP( 2, 4, true ) == 2 && jkx::BoardClassSlotJK3MP( 2, 4, false ) == 4 );
static_assert( jkx::BoardClassSlotJK3MP( 2, 0, false ) == 0 && jkx::BoardClassSlotJK3MP( 0, 0, true ) == 0 );
