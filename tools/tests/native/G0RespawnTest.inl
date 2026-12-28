// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/Respawn.h"

static_assert( jkx::RespawnDelayMP( true ) == 1000 && jkx::RespawnDelayMP( false ) == 1700 );
static_assert( !jkx::RespawnRequestedMP( 1000, 1000, 60, false, true, true ) );
static_assert( jkx::RespawnRequestedMP( 1001, 1000, 0, false, false, true ) );
static_assert( jkx::RespawnRequestedMP( 1001, 1000, 0, false, true, false ) );
static_assert( !jkx::RespawnRequestedMP( 61000, 1000, 60, false, false, false ) );
static_assert( jkx::RespawnRequestedMP( 61001, 1000, 60, false, false, false ) );
static_assert( !jkx::RespawnRequestedMP( 61001, 1000, 0, false, false, false ) );
static_assert( !jkx::RespawnRequestedMP( 2000, 1000, 0, true, false, false ) );
static_assert( jkx::RespawnRequestedMP( 2001, 1000, 0, true, false, false ) );
