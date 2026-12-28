// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/PushPolicy.h"

static_assert( jkx::PushAim( jkx::GAME_JK2, true, true, 20 ) == jkx::pushAim_t::Arc );
static_assert( jkx::PushAim( jkx::GAME_JK3, true, true, 20 ) == jkx::pushAim_t::Relative );
static_assert( jkx::PushAim( jkx::GAME_JK2, false, true, 4 ) == jkx::pushAim_t::Direction );
static_assert( jkx::PushAim( jkx::GAME_JK3, false, false, 2 ) == jkx::pushAim_t::Constant );
static_assert( jkx::PushAim( jkx::GAME_JK2, true, false, 2 ) == jkx::pushAim_t::Arc );
static_assert( jkx::PushSpeed( true, 4, 400 ) == 1000 && jkx::PushSpeed( true, 16, 0 ) == 0 );
static_assert( jkx::PushSpeed( false, 2, 0 ) == 1000 && jkx::PushSpeed( false, 2, 424 ) == 424 );
static_assert( !jkx::PushReady( 0, 1499, 500, 1000 ) && jkx::PushReady( 0, 1500, 500, 1000 ) );
static_assert( jkx::PushReady( 2048, 500, 500, 1000 ) && !jkx::PushReady( 2048, 501, 500, 1000 ) );
static_assert( jkx::PushReady( 2048, 250, 0, 1000 ) && !jkx::PushReady( 0, 250, 0, 1000 ) );
static_assert( jkx::PushActorSP( 9, true, false, false ) && !jkx::PushActorSP( 9, false, true, true ) );
static_assert( jkx::PushActorSP( 40, false, true, true ) && !jkx::PushActorSP( 40, false, true, false ) );
static_assert( jkx::PushJumpPadMP( jkx::GAME_JK2, 4, false ) && jkx::PushJumpPadMP( jkx::GAME_JK3, 16, false ) );
static_assert( jkx::PushJumpPadMP( jkx::GAME_JK3, 4, true ) && !jkx::PushJumpPadMP( jkx::GAME_JK3, 4, false ) );
