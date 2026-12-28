// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/ProbeFlight.h"

static_assert( jkx::ProbeHealth( 203, 0, 0 ) == 203 && jkx::ProbeHealth( 203, 0, 2 ) == 303 );
static_assert( jkx::ProbeHealth( 200, 125, 2 ) == 125 );
static_assert( jkx::ProbeChatterDue( false, true, false ) && !jkx::ProbeChatterDue( true, true, false ) );
static_assert( !jkx::ProbeChatterDue( false, false, true ) && jkx::ProbeChatterDue( true, true, true ) );
static_assert( !jkx::ProbeWaitForDrop( true, false, true ) && !jkx::ProbeWaitForDrop( false, true, true ) );
static_assert( jkx::ProbeWaitForDrop( false, false, true ) && !jkx::ProbeWaitForDrop( false, false, false ) );
static_assert( jkx::ProbeGoalDecay( -2, -24 ) == 0 && jkx::ProbeGoalDecay( 2, 24 ) == 0 );
static_assert( jkx::ProbeGoalDecay( 2, 25 ) == 2 && jkx::ProbeGoalDecay( -2, -25 ) == -2 );
static_assert( jkx::ProbeAdvances( 16385 ) && !jkx::ProbeAdvances( 16384.75f ) );
static_assert( !jkx::ProbeCanStrafe( 0.9f ) && jkx::ProbeCanStrafe( 0.901f ) );
