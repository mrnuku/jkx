// Copyright (C) 2026 JKX
#include "../../src/game/jkx/jk3sp/force/ThrowDefense.h"

static_assert( jkx::ThrowAbsorbCostJK3( 1 ) == 10 );
static_assert( jkx::ThrowAbsorbCostJK3( 2 ) == 50 );
static_assert( jkx::ThrowAbsorbCostJK3( 3 ) == 15 );
static_assert( !jkx::AbsorbCountersThrowJK3( 0, 1.0f ) );
static_assert( !jkx::AbsorbCountersThrowJK3( 3, 0.3f ) );
static_assert( jkx::AbsorbCountersThrowJK3( 1, 0.31f ) );
static_assert( !jkx::AbsorbCountersThrowJK3( 3, 1.0f, true ) );
static_assert( jkx::AbsorbedThrowStrengthJK3( 120, 3, 0 ) == 120 );
static_assert( jkx::AbsorbedThrowStrengthJK3( 120, 3, 1 ) == 60 );
static_assert( jkx::AbsorbedThrowStrengthJK3( 120, 3, 2 ) == 20 );
static_assert( jkx::AbsorbedThrowStrengthJK3( 120, 3, 3 ) == 12 );
static_assert( jkx::AbsorbedThrowStrengthJK3( 120, 1, 3 ) == 12 );
static_assert( jkx::BusyResistingThrowJK3( 100, 100, false ) );
static_assert( !jkx::BusyResistingThrowJK3( 101, 100, false ) );
static_assert( jkx::BusyResistingThrowJK3( 101, 100, true ) );
