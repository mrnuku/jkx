// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/ai/Scout.h"

static_assert( jkx::ScoutReachedSP( true, true, false, false, 40000 ) );
static_assert( !jkx::ScoutReachedSP( true, false, true, false, 1 ) );
static_assert( jkx::ScoutReachedSP( true, false, true, true, 40000 ) );
static_assert( !jkx::ScoutReachedSP( true, false, false, true, 1 ) );
static_assert( jkx::ScoutReachedSP( false, false, true, false, 10000 ) );
static_assert( !jkx::ScoutReachedSP( false, false, true, true, 10001 ) );
static_assert( !jkx::MayStopAtSightJK3( true, false, false ) );
static_assert( !jkx::MayStopAtSightJK3( false, true, true ) );
static_assert( jkx::MayStopAtSightJK3( false, true, false ) );
