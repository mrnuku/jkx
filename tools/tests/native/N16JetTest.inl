// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3sp/ai/RocketTrooper.h"

static_assert( jkx::JetDeadlineJK3( false, 1500, 0 ) == -1 );
static_assert( jkx::JetDeadlineJK3( false, 1500, 3000 ) == -1 );
static_assert( jkx::JetDeadlineJK3( true, 1500, 3000 ) == 4500 );
static_assert( jkx::JetDeadlineJK3( true, 1500, 10000 ) == 11500 );
static_assert( !jkx::JetBounceJK3( true, true ) );
static_assert( !jkx::JetBounceJK3( false, false ) );
static_assert( jkx::JetBounceJK3( false, true ) );
static_assert( jkx::JetJumpRange( true, 0, 32 ) && !jkx::JetJumpRange( true, 0, 31 ) );
static_assert( jkx::JetJumpRange( false, 150, 0 ) && !jkx::JetJumpRange( true, 150, 0 ) );
static_assert( jkx::JetJumpSightJK3( false, 499, 20, 60 ) );
static_assert( !jkx::JetJumpSightJK3( false, 500, 20, 60 ) );
static_assert( jkx::JetJumpSightJK3( true, 500, 20, 60 ) );
static_assert( !jkx::JetJumpSightJK3( true, 0, 21, 60 ) );
static_assert( !jkx::JetJumpSightJK3( true, 0, 20, 61 ) );
