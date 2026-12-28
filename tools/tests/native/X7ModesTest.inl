// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/ArenaStart.h"
#include "../../../src/game/jkx/mp/ArenaScore.h"
#include "../../../src/game/jkx/mp/ArenaSpecial.h"

static_assert( jkx::SagaFallbackMP( true, false, false ) );
static_assert( !jkx::SagaFallbackMP( true, false, true ) );
static_assert( !jkx::SagaFallbackMP( true, true, false ) );
static_assert( jkx::SagaFallbackMP( false, true, false ) );
static_assert( jkx::arenaSpawnFeetMP == -15.0f );
static_assert( jkx::arenaTopMP - jkx::arenaBottomMP == 64.0f );
static_assert( jkx::arenaHalfWidthMP == 15.0f );
static_assert( !jkx::SpawnBlockerMP( true, true, true, false ) );
static_assert( jkx::SpawnBlockerMP( false, false, true, false ) );
static_assert( jkx::SpawnBlockerMP( true, false, false, true ) );
static_assert( !jkx::SpawnBlockerMP( false, false, false, true ) );
static_assert( !jkx::SpawnBlockerMP( true, false, false, false ) );
