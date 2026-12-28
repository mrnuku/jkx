// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/Victory.h"

static_assert( jkx::VictoryOwner( false, false, false ) );
static_assert( jkx::VictoryOwner( false, true, true ) );
static_assert( !jkx::VictoryOwner( true, false, true ) );
static_assert( !jkx::VictoryOwner( true, true, false ) );
static_assert( jkx::VictoryOwner( true, true, true ) );
static_assert( !jkx::VictoryCommander( 3, 3, 0 ) );
static_assert( !jkx::VictoryCommander( 3, 4, 1 ) );
static_assert( jkx::VictoryCommander( 3, 4, 0 ) );
static_assert( !jkx::VictoryReady( 0, 1000 ) );
static_assert( !jkx::VictoryReady( 1000, 1000 ) );
static_assert( jkx::VictoryReady( 1000, 1001 ) );
