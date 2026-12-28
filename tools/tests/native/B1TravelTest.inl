// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ai/BotTravel.h"

static_assert( jkx::BotFallbackMP( true, true ) == jkx::botFallback_t::fire );
static_assert( jkx::BotFallbackMP( false, true ) == jkx::botFallback_t::advance );
static_assert( jkx::BotFallbackMP( false, false ) == jkx::botFallback_t::turn );
static_assert( !jkx::BotLiftApproachMP( 15, 101 ) );
static_assert( jkx::BotLiftApproachMP( 16, 101 ) );
static_assert( jkx::BotLiftApproachMP( 63, 65 ) );
static_assert( !jkx::BotLiftApproachMP( 64, 65 ) );
static_assert( !jkx::BotLiftApproachMP( 63, 64 ) );
static_assert( !jkx::BotUseReadyMP( 999, 1000 ) && !jkx::BotUseReadyMP( 1000, 1000 ) &&
			   jkx::BotUseReadyMP( 1001, 1000 ) );
static_assert( jkx::BotJumpActionMP( true, false ) && !jkx::BotJumpActionMP( true, true ) &&
			   !jkx::BotJumpActionMP( false, true ) );
static_assert( jkx::BotVerticalMoveMP( true, true ) == 0 && jkx::BotVerticalMoveMP( false, true ) == -127 &&
			   jkx::BotVerticalMoveMP( true, false ) == 127 && jkx::BotVerticalMoveMP( false, false ) == 0 );
static_assert( jkx::BotUseNearbyMP( 1 ) && jkx::BotUseNearbyMP( 4 ) && !jkx::BotUseNearbyMP( 5 ) );
static_assert( jkx::BotIgnoreRocketMP( 0, 0, false ) && jkx::BotIgnoreRocketMP( 0, 1, true ) );
static_assert( !jkx::BotIgnoreRocketMP( 1, 0, true ) && !jkx::BotIgnoreRocketMP( 1, 2, false ) );
