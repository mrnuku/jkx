// Copyright (C) 2026 JKX
#include "src/game/jkx/movement/Trajectory.h"

namespace {
struct missileHeadingTest_t {
	float x;
	float y;
	float z;

	constexpr float LengthSqr( ) const {
		return x * x + y * y + z * z;
	}
};

static_assert( jkx::MissileHeadingSource( missileHeadingTest_t{ } ).z == 1.0f );
static_assert( jkx::MissileHeadingSource( missileHeadingTest_t{ 2, 0, 0 } ).z == 0.0f );
static_assert( jkx::MissileHeadingSource( missileHeadingTest_t{ 0, 0, -2 } ).z == -2.0f );
// Direct damage takes the full step, while a bounce halfway through uses half.
static_assert( jkx::GravityDelta( 10.0f, -800.0f, 0.02f ) == -6.0f );
static_assert( jkx::GravityDelta( 10.0f, -800.0f, 0.01f ) == 2.0f );
}

static_assert( jkx::BounceLeadSP( 16, 0.0f ) == 26 );
static_assert( jkx::BounceLeadSP( 16, 0.49f ) == 19 );
static_assert( jkx::BounceLeadSP( 16, 1.0f ) == 10 );
// The previous contact's lead advances gravity, but only the new frame
// participates in calculating the fraction of a second hit.
static_assert( jkx::GravityDelta( 60, -1, jkx::BounceLeadSP( 16, 0.49f ) + int( 16 * 0.5f ) ) == 33 );
