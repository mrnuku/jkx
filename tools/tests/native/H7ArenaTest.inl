// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ArenaSound.h"
#include "src/game/jkx/mp/ChargedJump.h"

static_assert( !jkx::ReturningHumJK2MP( false, 513 * 513 ) );
static_assert( jkx::ReturningHumJK2MP( false, 512 * 512 ) );
static_assert( jkx::ReturningHumJK2MP( false, 32 * 32 ) );
static_assert( jkx::ReturningHumJK2MP( true, 600 * 600 ) );
static_assert( jkx::jumpTrackerMP == 1 && jkx::rageTrackerMP == 4 );
static_assert( jkx::JumpCueActiveMP( 175.78125f, 1, 10 ) );
static_assert( !jkx::JumpCueActiveMP( 420.0f, 1, 10 ) );
static_assert( jkx::JumpCueActiveMP( 420.0f, 2, 10 ) );
static_assert( !jkx::JumpCueActiveMP( 175.78125f, 3, 9 ) );
static_assert( !jkx::JumpCueActiveMP( 0.0f, 3, 100 ) );
