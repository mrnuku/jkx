// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3sp/vehicle/Transfer.h"

static_assert( jkx::SavedJumpSideJK3( 99, 100, -0.5f, 127, 49 ) == -1 );
static_assert( jkx::SavedJumpSideJK3( 99, 100, 0.5f, -127, -49 ) == 1 );
static_assert( !jkx::SavedJumpSideJK3( 100, 100, 0.5f, 127, 0 ) );
static_assert( !jkx::SavedJumpSideJK3( 99, 100, 0.5f, 0, 0 ) );
static_assert( !jkx::SavedJumpSideJK3( 99, 100, 0.5f, 127, 50 ) );
static_assert( !jkx::SavedJumpSideJK3( 99, 100, 0.5f, 127, -50 ) );
