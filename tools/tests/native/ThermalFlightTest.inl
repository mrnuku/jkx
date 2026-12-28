// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/weapon/ThermalRoll.h"

// Halfway through a one-second arc the same launch gains 50 units when
// gravity falls from 800 to 400. An outgoing push scales only the delta.
static_assert( jkx::ThermalPositionSP( 10.0f, 600.0f, -800.0f, 0.5f ) == 210.0f );
static_assert( jkx::ThermalPositionSP( 10.0f, 600.0f, -400.0f, 0.5f ) == 260.0f );
static_assert( jkx::ThermalPositionSP( 10.0f, 750.0f, -400.0f, 0.5f ) == 335.0f );
static_assert( jkx::ThermalHitTimeSP( 100, 117, 0.5f ) == 108 );
static_assert( 117 - jkx::ThermalLeadSP( 17, 0.5f ) == 98 );
static_assert( jkx::GravityDelta( 600.0f, -800.0f, 0.125f ) == 500.0f );
static_assert( jkx::GravityDelta( 600.0f, -800.0f, 0.25f ) == 400.0f );
