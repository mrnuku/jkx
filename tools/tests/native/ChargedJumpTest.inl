// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ChargedJump.h"
#include "src/game/jkx/mp/ai/Jump.h"

static_assert( jkx::ChargedJumpRight( 127, 0 ) == 0 );
static_assert( jkx::ChargedJumpRight( -127, -127 ) == -50 );
static_assert( jkx::ChargedJumpRight( 0, 127 ) == 100 );
static_assert( !jkx::ChargedJumpReadySP( 0, true, false, 100 ) );
static_assert( !jkx::ChargedJumpReadySP( 1, true, true, 100 ) );
static_assert( !jkx::ChargedJumpReadySP( 2, false, false, 100 ) );
static_assert( jkx::ChargedJumpReadySP( 3, true, false, 1 ) );
static_assert( jkx::ChargeJumpStepMP( 0, 1 ) == 175.78125f );
static_assert( jkx::ChargeJumpStepMP( 400, 1 ) == 420 );
static_assert( jkx::ChargeJumpStepMP( 500, 2 ) == 590 );
static_assert( jkx::ChargeJumpStepMP( 750, 3 ) == 840 );
static_assert( jkx::ChargedLaunchMP( 264, -31 ) == 595 );
static_assert( jkx::ChargedLaunchMP( 265, -29 ) == 236 );
static_assert( jkx::BotJumpHoldMP( true, true, true ) == 0 );
static_assert( jkx::BotJumpHoldMP( true, true, false ) == 100 );
static_assert( jkx::BotJumpHoldMP( true, false, false ) == 500 );
