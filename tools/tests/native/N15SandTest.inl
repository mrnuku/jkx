// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3sp/ai/SandPolicy.h"
static_assert( jkx::SandScore( 2500, 40000 ) == -37500 );
static_assert( jkx::SandScore( 40000, 40000 ) == 0 );
static_assert( jkx::SandChase( 3000, 128 ) );
static_assert( !jkx::SandChase( 3001, 128 ) );
static_assert( !jkx::SandChase( 0, 127 ) );
static_assert( !jkx::SandMiss( 10000 ) && jkx::SandMiss( 10001 ) && !jkx::SandMiss( 250000 ) );
static_assert( jkx::SandThrow( 0 ) == 45 && jkx::SandThrow( 175 ) == 30 );
static_assert( jkx::SandPush( 69 ) && !jkx::SandPush( 70 ) );
