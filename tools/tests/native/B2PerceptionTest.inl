// Copyright (C) 2026 JKX
#include "src/game/jkx/jk2mp/ai/BotCombat.h"

static_assert( !jkx::BotReactionReadyMP( 200, 200, 10200 ) );
static_assert( jkx::BotReactionReadyMP( 201, 200, 8202 ) );
static_assert( !jkx::BotReactionReadyMP( 201, 200, 8201 ) );
static_assert( jkx::BotRetainsTrickedMP( false, 256, 200 ) );
static_assert( jkx::BotRetainsTrickedMP( false, 257, 150 ) );
static_assert( !jkx::BotRetainsTrickedMP( false, 257, 151 ) );
static_assert( jkx::BotRetainsTrickedMP( true, 64, 500 ) );
static_assert( !jkx::BotRetainsTrickedMP( true, 65, 0 ) );
static_assert( jkx::BotAcquiresMP( 256, 500, 0, true, 99 ) );
static_assert( !jkx::BotAcquiresMP( 256, 500, 0, true, 100 ) );
static_assert( jkx::BotAcquiresMP( 255, 500, 0, true, 500 ) );
static_assert( !jkx::BotAcquiresMP( 100, 100, 0, false, 0 ) );
static_assert( !jkx::BotAcquiresMP( 100, 128, 228, false, 0 ) );
static_assert( jkx::BotAcquiresMP( 100, 128, 229, false, 0 ) );
static_assert( !jkx::BotMasterOpponentMP( false, false, 1 ) );
static_assert( jkx::BotMasterOpponentMP( true, false, 500 ) );
static_assert( jkx::BotMasterOpponentMP( false, true, 350 ) );
static_assert( !jkx::BotMasterOpponentMP( false, true, 351 ) );
