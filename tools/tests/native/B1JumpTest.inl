// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ai/RouteJump.h"

static_assert( jkx::BotChargeAvailableMP( 0, 124.0f ) );
static_assert( !jkx::BotChargeAvailableMP( 0, 125.0f ) );
static_assert( jkx::BotChargeAvailableMP( 1, 319.0f ) );
static_assert( !jkx::BotChargeAvailableMP( 1, 320.0f ) );
static_assert( !jkx::BotChargeAvailableMP( 2, 490.0f ) );
static_assert( jkx::BotChargeAvailableMP( 3, 739.0f ) );
static_assert( !jkx::BotChargeAvailableMP( 3, 740.0f ) );

static_assert( !jkx::BotShorterRouteMP( 200, 136, 3, 0 ) );
static_assert( jkx::BotShorterRouteMP( 200, 135.5f, 2, 2 ) );
static_assert( !jkx::BotShorterRouteMP( 200, 135, 1, 2 ) );
static_assert( !jkx::BotShorterRouteMP( -1, 0, 3, 999 ) );
static_assert( jkx::BotShorterRouteMP( 64, -1, 0, 0 ) );
static_assert( jkx::BotShorterRouteMP( -1, 500, 0, 0 ) );

static_assert( jkx::AuthoredTrailLengthMP( 0, true, true, true ) );
static_assert( !jkx::AuthoredTrailLengthMP( -1, true, true, true ) );
static_assert( !jkx::AuthoredTrailLengthMP( 200, false, true, true ) );
static_assert( !jkx::AuthoredTrailLengthMP( 200, true, false, true ) );
static_assert( !jkx::AuthoredTrailLengthMP( 200, true, true, false ) );
