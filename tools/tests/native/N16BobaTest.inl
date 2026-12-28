// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3sp/ai/Infantry.h"

static_assert( jkx::BOBA_FLAME_MS == 3000 );
static_assert( !jkx::BobaFireReady( jkx::weapon_t::WP_NONE, 20, 0 ) );
static_assert( jkx::BobaFireReady( jkx::weapon_t::WP_BLASTER, 128, 999 ) );
static_assert( !jkx::BobaFireReady( jkx::weapon_t::WP_DISRUPTOR, 500, 1000 ) );
// The missile tactic can start before Fett is far enough to fire.
static_assert( jkx::BobaRocketRange( 400 ) && !jkx::BobaFireReady( jkx::weapon_t::WP_ROCKET_LAUNCHER, 400, 0 ) );
static_assert( jkx::BobaFireReady( jkx::weapon_t::WP_ROCKET_LAUNCHER, 401, 999 ) );
static_assert( !jkx::BobaBlockedJump( false, false, 1000 ) && jkx::BobaBlockedJump( false, false, 1001 ) );
static_assert( !jkx::BobaBlockedJump( true, false, 3000 ) && jkx::BobaBlockedJump( true, false, 3001 ) );
static_assert( !jkx::BobaBlockedJump( true, true, 5000 ) );
static_assert( jkx::BobaDirection( 0.4f, -1.0f ) == 0 && jkx::BobaDirection( -0.4f, 1.0f ) == 1 );
static_assert( jkx::BobaResponse( true, 0, 0 ) == jkx::bobaResponse_t::Resist );
static_assert( jkx::BobaResponse( false, 0, 0 ) == jkx::bobaResponse_t::Fall );
