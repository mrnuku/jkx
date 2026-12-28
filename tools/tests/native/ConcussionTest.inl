// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/Concussion.h"

namespace concussionTest {
using jkx::disruptorTarget_t;
static_assert( jkx::ConcussionRecoilTimeJK3MP( true ) == 100 );
static_assert( jkx::ConcussionRecoilTimeJK3MP( false ) == 250 );
static_assert( jkx::ConcussionThroughJK3MP( 1, disruptorTarget_t::ACTOR, true, false ) );
static_assert( !jkx::ConcussionThroughJK3MP( 1, disruptorTarget_t::ACTOR, false, false ) );
static_assert( jkx::ConcussionThroughJK3MP( 2, disruptorTarget_t::MODEL, false, false ) );
static_assert( !jkx::ConcussionThroughJK3MP( 2, disruptorTarget_t::MOVER, true, false ) );
static_assert( jkx::ConcussionThroughJK3MP( 2, disruptorTarget_t::SOLID, true, false ) );
static_assert( !jkx::ConcussionThroughJK3MP( 2, disruptorTarget_t::SOLID, false, false ) );
static_assert( !jkx::ConcussionThroughJK3MP( 3, disruptorTarget_t::ACTOR, true, false ) );
static_assert( jkx::ConcussionThroughJK3MP( 1, disruptorTarget_t::ACTOR, false, true ) );
static_assert( !jkx::ConcussionThroughJK3MP( 3, disruptorTarget_t::ACTOR, true, true ) );
}

static_assert( !jkx::ConcussionThroughJK3MP( 1, jkx::disruptorTarget_t::GALAK_MECH, true, false ) );
