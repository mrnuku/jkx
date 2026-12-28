// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/ai/BotTraps.h"

static_assert( !jkx::BotHasTrapMP( 1 << 10, 10, 1 ) );
static_assert( jkx::BotHasTrapMP( 1 << 10, 10, 2 ) );
static_assert( !jkx::BotHasTrapMP( 1 << 10, 11, 3 ) );
static_assert( jkx::BotHasTrapMP( 1 << 11, 11, 2 ) );
static_assert( !jkx::BotPlantNearMP( 10, 10, 512, 0 ) );
static_assert( !jkx::BotPlantNearMP( 10, 10, 100, 256 ) );
static_assert( jkx::BotPlantNearMP( 10, 10, 511, 255 ) );
static_assert( jkx::BotPlantNearMP( 10, 11, 512, 256 ) );
static_assert( jkx::BotGuessPackMP( false, 5099, 100 ) );
static_assert( !jkx::BotGuessPackMP( false, 5100, 100 ) );
static_assert( jkx::BotGuessPackMP( true, 5100, 100 ) );
static_assert( jkx::BotPackRangeMP( 255, 255 ) );
static_assert( !jkx::BotPackRangeMP( 256, 512 ) );
static_assert( !jkx::BotPackRangeMP( 128, 127 ) );
