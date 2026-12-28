// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/ai/Route.h"

static_assert( jkx::MayUseLastWaypointJK3( 3, 3, 8, 8, false ) );
static_assert( !jkx::MayUseLastWaypointJK3( 3, 3, 8, 8, true ) );
static_assert( !jkx::MayUseLastWaypointJK3( 3, 4, 8, 8, false ) );
static_assert( !jkx::MayUseLastWaypointJK3( 3, 3, 8, 9, false ) );
static_assert( !jkx::MayUseLastWaypointJK3( 3, 3, 0, 0, false ) );
