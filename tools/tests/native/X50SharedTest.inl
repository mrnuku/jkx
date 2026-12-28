// Copyright (C) 2026 JKX
#include "src/game/jkx/ai/ProbeFlight.h"

namespace {
constexpr bool CheckProbeRanged( ) {
	for ( int i = 0; i < 16; ++i ) {
		const bool				 visible = ( i & 1 ) != 0;
		const bool				 chase	 = ( i & 2 ) != 0;
		const bool				 ready	 = ( i & 4 ) != 0;
		const bool				 remote	 = ( i & 8 ) != 0;
		const jkx::probeRanged_t action	 = jkx::ProbeRanged( visible, chase, ready, remote );
		if ( action.hunt != chase ) {
			return false;
		}
		if ( !visible && chase ) {
			if ( action.fire || action.face ) {
				return false;
			}
		} else if ( action.fire != ready || action.face == remote ) {
			return false;
		}
	}
	return true;
}

constexpr bool CheckProbeDelay( int skill, bool remote, int low, int high ) {
	const int last = jkx::ProbeDelayCount( skill, remote ) - 1;
	return jkx::ProbeDelay( skill, remote, 0 ) == low && jkx::ProbeDelay( skill, remote, last ) == high;
}

static_assert( CheckProbeRanged( ) );
static_assert( CheckProbeDelay( 0, false, 500, 3000 ) );
static_assert( CheckProbeDelay( 1, false, 300, 1500 ) );
static_assert( CheckProbeDelay( 2, false, 500, 2000 ) );
static_assert( CheckProbeDelay( 1, true, 500, 3000 ) );
static_assert( CheckProbeDelay( 2, true, 500, 3000 ) );
static_assert( !jkx::ProbeCanStrafe( 0.9f ) && jkx::ProbeCanStrafe( 0.9001f ) );
static_assert( !jkx::ProbeAdvances( 16384.9f ) && jkx::ProbeAdvances( 16385.0f ) );
} // namespace
