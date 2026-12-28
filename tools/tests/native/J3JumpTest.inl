// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/JediJumpPolicy.h"

static_assert( jkx::JediJumpSegmentMask( 3, 4, 10, 11 ) == 7 );
static_assert( jkx::JediJumpSegmentMask( 3, 4, 10, 10 ) == 7 );
static_assert( jkx::JediJumpSegmentMask( 7, 4, 10, 9 ) == 3 );
static_assert( !jkx::JediJumpSupported( false, 1.0f, false ) );
static_assert( jkx::JediJumpSupported( true, 1.0f, false ) );
static_assert( jkx::JediJumpSupported( false, 0.9f, false ) );
static_assert( !jkx::JediJumpSupported( true, 0.0f, true ) );
static_assert( !jkx::JediJumpSupported( false, 0.9f, true ) );
