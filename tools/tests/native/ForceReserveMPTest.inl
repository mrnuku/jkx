// Copyright (C) 2026 JKX
#include "src/game/jkx/jk2mp/ForceRegen.h"
#include "src/game/jkx/jk3mp/ForceRegen.h"
#include "src/game/jkx/mp/Seeing.h"

namespace {
constexpr bool ForceReserveReplayMP( ) {
	int energy = 100;
	int next   = 0;
	jkx::RegenerateForceJK2MP( 16, 200, false, false, next, energy );
	energy -= 20;
	if ( jkx::RegenerateForceJK2MP( 216, 200, false, false, next, energy ) || energy != 80 ||
		 jkx::RegenerateForceJK2MP( 217, 200, false, false, next, energy ) != 1 || next != 417 ) {
		return false;
	}
	const int fast = jkx::ForceRegenIntervalJK3MP( 200, false, 0, 0, true );
	// Replaying after a blocked interval owes pulses at 500, 540 and 580.
	jkx::RegenerateForceJK3MP( 500, fast, true, true, next, energy );
	int replayEnergy = energy;
	int replayNext	 = next;
	jkx::RegenerateForceJK3MP( 620, fast, false, true, next, energy );
	for ( int i = 501; i <= 620; ++i ) {
		jkx::RegenerateForceJK3MP( i, fast, false, true, replayNext, replayEnergy );
	}
	return energy == 99 && replayEnergy == energy && next == 620 && replayNext == next;
}

static_assert( ForceReserveReplayMP( ) );

constexpr bool ForceExpenseMP( ) {
	int energy = 3;
	int next   = 0;
	if ( !jkx::DrainGripJK3MP( 16, next, energy ) || energy != 2 || next != 116 ||
		 !jkx::DrainGripJK3MP( 116, next, energy ) || energy != 2 || !jkx::DrainGripJK3MP( 128, next, energy ) ||
		 energy != 1 || jkx::DrainGripJK3MP( 240, next, energy ) || energy != 0 ||
		 jkx::DrainGripJK3MP( 352, next, energy ) || energy != 0 ) {
		return false;
	}
	// A later Speed cast keeps Sight from being cancelled, even when
	// Sight's own original 1500 ms have elapsed.
	energy			 = 20;
	int		  sight	 = 0;
	const int shared = jkx::ForceCancelTimeMP( 900, 0, false );
	return jkx::ForceSeeingMP( 1, 100, energy, sight, 0 ) && jkx::ForceCancelTimeMP( 1700, shared, true ) == 2400 &&
		   !jkx::ForceSeeingMP( 1, 2400, energy, sight, shared ) &&
		   jkx::ForceSeeingMP( 1, 2401, energy, sight, shared ) && !sight;
}

static_assert( ForceExpenseMP( ) );
static_assert( jkx::ForceRegenIntervalJK3MP( 1, false, 0, 0, true ) == 1 );
static_assert( jkx::ForceRegenIntervalJK3MP( 207, false, 0, 0, true ) == 41 );
static_assert( jkx::ForceBoonReserveMP( 100, 70 ) == 85 );
static_assert( jkx::ForceBoonReserveMP( 85, 82 ) == 84 );
static_assert( jkx::ForceBoonReserveMP( 85, 84 ) == 84 );
static_assert( jkx::ForceBoonReserveMP( 85, 91 ) == 91 );
static_assert( jkx::ForceBoonReserveMP( 0, 70 ) == 70 );
}
