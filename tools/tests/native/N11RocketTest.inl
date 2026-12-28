// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3sp/ai/RocketTrooper.h"

static_assert( jkx::RocketDampedJK3( 999, 1000, 0 ) && jkx::RocketDampedJK3( 999, 0, 1000 ) );
static_assert( !jkx::RocketDampedJK3( 1000, 1000, 1000 ) && jkx::RocketDampedJK3( 1000, 1000, 1001 ) );
static_assert( jkx::RocketFrictionJK3( -1 ) == 0 && jkx::RocketFrictionJK3( 10 ) == 7 );
static_assert( jkx::RocketFrictionJK3( 2, 2 ) == 0 );
static_assert( jkx::RocketLiftJK3( 299, false ) == 449 );
static_assert( jkx::RocketLiftJK3( 301, true ) == 301 && jkx::RocketLiftJK3( 301, false ) == 300 );
static_assert( jkx::RocketStrafeTimeJK3( true, 0 ) == 1500 && jkx::RocketStrafeTimeJK3( false, 1 ) == 4000 );
static_assert( jkx::RocketClearAlternateJK3( jkx::weapon_t::WP_FLECHETTE, true, 16383 ) );
static_assert( !jkx::RocketClearAlternateJK3( jkx::weapon_t::WP_REPEATER, true, 16384 ) );
static_assert( !jkx::RocketClearAlternateJK3( jkx::weapon_t::WP_CONCUSSION, true, 16383 ) );
static_assert( jkx::RocketCoverWindowJK3( false, true, 1, 10000 ) );
static_assert( !jkx::RocketCoverWindowJK3( false, true, 1, 10001 ) );
static_assert( !jkx::RocketCoverWindowJK3( true, true, 1, 10000 ) );
static_assert( !jkx::RocketCoverWindowJK3( false, false, 1, 2 ) );
static_assert( jkx::RocketConcussionAltJK3( true, 1 ) && !jkx::RocketConcussionAltJK3( true, 0 ) );
static_assert( !jkx::RocketConcussionAltJK3( false, 30 ) );
static_assert( jkx::RocketPointFlagsJK3( 256 * 256 - 1 ) == ( jk2::CP_CLEAR | jk2::CP_RETREAT ) );
static_assert( jkx::RocketPointFlagsJK3( 256 * 256 ) == jk2::CP_CLEAR );
static_assert( jkx::RocketPointFlagsJK3( 2048 * 2048 ) == jk2::CP_CLEAR );
static_assert( jkx::RocketPointFlagsJK3( 2048 * 2048 + 1 ) == ( jk2::CP_CLEAR | jk2::CP_APPROACH_ENEMY ) );
