// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/Behavior.h"
#include "src/game/jkx/ai/Waypoints.h"

namespace {
static_assert( jkx::ReachedSearchGoal( true, 1023, -96 ) );
static_assert( jkx::ReachedSearchGoal( true, 1023, 23 ) );
static_assert( !jkx::ReachedSearchGoal( true, 1023, 24 ) );
static_assert( !jkx::ReachedSearchGoal( true, 1024, 0 ) );
static_assert( jkx::ReachedSearchGoal( false, 63, 0 ) );
static_assert( !jkx::ReachedSearchGoal( false, 63, -1 ) );
static_assert( jkx::ArenaOrderJK3MP( true, 0, false ) == jkx::arenaOrder_t::Default );
static_assert( jkx::ArenaOrderJK3MP( true, 1, false ) == jkx::arenaOrder_t::Wander );
static_assert( jkx::ArenaOrderJK3MP( true, 2, false ) == jkx::arenaOrder_t::Search );
static_assert( jkx::ArenaOrderJK3MP( true, 3, false ) == jkx::arenaOrder_t::Search );
static_assert( jkx::ArenaOrderJK3MP( true, 3, true ) == jkx::arenaOrder_t::Default );
static_assert( jkx::ArenaOrderJK3MP( false, 3, false ) == jkx::arenaOrder_t::Default );
static_assert( jkx::ArenaOrderJK3MP( true, 35, false ) == jkx::arenaOrder_t::Cinematic );
static_assert( jkx::ArenaOrderJK3MP( false, 32, true ) == jkx::arenaOrder_t::Cinematic );
}
