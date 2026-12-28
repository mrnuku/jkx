// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/gamesys/ActorPose.h"

// Only Outcast observers wait for a cycling animation to wrap.
static_assert( !jkx::AcceptBodyRateMP( false, false, false, 12, 4 ) );
static_assert( jkx::AcceptBodyRateMP( false, false, false, 12, 1 ) );
static_assert( jkx::AcceptBodyRateMP( false, false, false, 1, 0 ) );
static_assert( jkx::AcceptBodyRateMP( true, false, false, 12, 4 ) );
static_assert( jkx::AcceptBodyRateMP( false, true, false, 12, 4 ) );
static_assert( jkx::AcceptBodyRateMP( false, false, true, 12, 4 ) );
static_assert( jkx::BodyRateMP( true, true, 1.0f ) == 1.7f );
static_assert( jkx::BodyRateMP( true, false, 1.7f ) == 1.0f );
static_assert( jkx::BodyRateMP( false, true, 1.7f ) == 1.3f );
static_assert( jkx::BodyRateMP( false, true, 1.0f ) == 1.0f );
static_assert( jkx::BodyRateMP( false, false, 1.7f ) == 1.7f );

static_assert( jkx::ScriptLegYawSP( false, true, 0, 37 ).Offset( 90 ) == -53 );
static_assert( jkx::ScriptLegYawSP( false, false, 12, 90 ).Offset( 90 ) == -78 );
static_assert( jkx::ScriptLegYawSP( false, false, 0, 90 ).locked );
static_assert( !jkx::ScriptLegYawSP( true, false, 0, 90 ).locked );
static_assert( jkx::LegTurnSP( 0, 150, true, true, 1 ) == -5 );
static_assert( jkx::LegTurnSP( -20, 151, true, true, 1 ) == -10 );
static_assert( jkx::LegTurnSP( 30, 0, false, false, 2 ) == 10 );
static_assert( jkx::LegTurnSP( 120, 45, true, false, 1 ) == 60 );
static_assert( jkx::LegTurnSP( 0, -90, true, false, 2 ) == -10 );
static_assert( jkx::CorrectMotionSP( 1, true, false, false, false ) );
static_assert( !jkx::CorrectMotionSP( 0, true, false, false, false ) );
static_assert( !jkx::CorrectMotionSP( 2, false, false, false, false ) );
static_assert( !jkx::CorrectMotionSP( 2, true, true, false, false ) );
static_assert( !jkx::CorrectMotionSP( 2, true, false, true, false ) );
static_assert( !jkx::CorrectMotionSP( 2, true, false, false, true ) );
