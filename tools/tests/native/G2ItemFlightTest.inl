// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/ItemFlight.h"

// Launch vertically at 600 under gravity 800. At 500 ms the native body
// is at 200 with velocity 200. Gravity 400 must re-evaluate from launch.
static_assert( jkx::GravityDelta( 200.0f, 400.0f, 0.5f ) == 400.0f );
static_assert( 200.0f + ( 400.0f + jkx::ItemSweepBiasSP( -400.0f, 400.0f, 0.5f, 0.25f ) ) * 0.25f == 337.5f );
// A halfway hit uses the derivative of the arc, not the sweep velocity.
static_assert( jkx::GravityDelta( 400.0f, -400.0f, 0.125f ) == 350.0f );
// Zero gravity samples a straight line from the same base before friction.
static_assert( 200.0f + ( 600.0f + jkx::ItemSweepBiasSP( 0.0f, 800.0f, 0.5f, 0.25f ) ) * 0.25f == 450.0f );
// A rebound or friction step starts a fresh segment with no inherited displacement.
static_assert( jkx::ItemSweepBiasSP( -800.0f, -800.0f, 0.0f, 0.25f ) == -100.0f );
static_assert( jkx::ItemSweepBiasSP( -800.0f, 0.0f, 0.5f, 0.25f ) == -100.0f );
