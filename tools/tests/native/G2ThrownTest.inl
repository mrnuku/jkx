// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/entity/ObjectImpact.h"

// A rebound a quarter of the way through the last tick has 75 ms left
// to travel, even when the next tick itself only lasts another 50 ms.
static_assert( jkx::ObjectEpochSP( 100, 200, 0.25f, false ) == 125 );
static_assert( jkx::ObjectEpochSP( 100, 200, 0.25f, true ) == 200 );
static_assert( jkx::ObjectEpochSP( 100, 117, 0.5f, false ) == 108 );
static_assert( jkx::ObjectSweepSP( 50.0f, 200.0f, -800.0f, 50.0f, 0.125f ) == 18.75f );
// Reusing the base advances only the difference from the last endpoint.
static_assert( jkx::ObjectSweepSP( 50.0f, 200.0f, -800.0f, 68.75f, 0.25f ) == 6.25f );
static_assert( jkx::ObjectSweepSP( 50.0f, 200.0f, -400.0f, 68.75f, 0.25f ) == 18.75f );
static_assert( jkx::ObjectSweepSP( 50.0f, 200.0f, 0.0f, 68.75f, 0.25f ) == 31.25f );
