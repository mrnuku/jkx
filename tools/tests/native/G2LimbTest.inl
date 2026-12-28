// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/ItemFlight.h"

// A halfway collision in a 30 ms frame starts a new limb segment 25 ms
// before the frame ended. The next 100 ms sweep starts at that epoch.
static_assert( jkx::BounceLeadSP( 30, 0.5f ) == 25 );
static_assert( jkx::ItemSweepBiasSP( -800.0f, -400.0f, 0.0f, 0.125f ) == -50.0f );
static_assert( jkx::GravityDelta( 200.0f, -800.0f, 0.125f ) == 100.0f );
// At 125 ms the limb has risen 18.75 units. Switching to gravity 400
// during the next sweep must reach 37.5 at 250 ms, with speed 100.
static_assert( jkx::GravityDelta( 100.0f, 400.0f, 0.125f ) == 150.0f );
static_assert( 18.75f + ( 150.0f + jkx::ItemSweepBiasSP( -400.0f, 400.0f, 0.125f, 0.125f ) ) * 0.125f == 37.5f );
static_assert( jkx::GravityDelta( 150.0f, -400.0f, 0.125f ) == 100.0f );
