// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/weapon/Disruptor.h"

static_assert( jkx::ConcussionRings( 0 ) == 0 );
static_assert( jkx::ConcussionRings( 64 ) == 1 );
static_assert( jkx::ConcussionRings( 64.5f ) == 2 );
static_assert( jkx::ConcussionRings( 8192 ) == 128 );
static_assert( jkx::ConcussionBeamLength( true, 64 ) == 0 );
static_assert( jkx::ConcussionBeamLength( true, 128 ) == 64 );
static_assert( jkx::ConcussionBeamLength( true, 129 ) == 128 );
static_assert( jkx::ConcussionBeamLength( false, 129 ) == 129 );
