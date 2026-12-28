// Copyright (C) 2026 JKX
#include "src/game/jkx/ai/DroidDeath.h"
#include "src/game/jkx/ai/ProbeFlight.h"
#include "src/game/jkx/jk3mp/ai/BobaFett.h"

namespace {
// Mouse, probe and heavy droid effects are measured from Raven currentOrigin.
static_assert( jkx::MouseDeathOffset( ) == -20 && 24 + jkx::MouseDeathOffset( ) == 4 );
static_assert( jkx::ProbeDeathOffset( ) == 50 && jkx::HeavyDroidDeathOffset( ) == -15 );
static_assert( !jkx::BobaIgniteJK3MP( true, false ) && !jkx::BobaIgniteJK3MP( false, true ) );
static_assert( jkx::BobaFlameJK3MP( 128 * 128, false, true ) && !jkx::BobaFlameJK3MP( 128 * 128, true, false ) );

// An expired patrol interval remains due throughout anger. The first
// command after anger can immediately choose a new sample and interval.
constexpr int ProbeFirstTalkXL( bool engaged, int patrol, int anger ) {
	for ( int now = 100; now <= 110; ++now ) {
		if ( jkx::ProbeChatterDue( engaged, patrol < now, anger < now ) ) {
			return now;
		}
	}
	return -1;
}

static_assert( ProbeFirstTalkXL( true, 99, 104 ) == 105 );
static_assert( ProbeFirstTalkXL( false, 99, 104 ) == 100 );
static_assert( ProbeFirstTalkXL( true, 109, 104 ) == 110 );
static_assert( ProbeFirstTalkXL( true, 99, 110 ) == -1 );
} // namespace
