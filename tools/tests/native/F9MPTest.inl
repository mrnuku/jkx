// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/SpecificPower.h"
#include "src/game/jkx/mp/WeaponHand.h"

constexpr bool ForceReplayTestMP( bool academy ) {
	using fp = jkx::forceLoadout_t;
	// A correction can shift the first affordable press earlier or later.
	// Replay from the same acknowledged latch twice, then advance the ack.
	bool first	= false;
	bool second = false;
	for ( int correction = 0; correction < 2; ++correction ) {
		bool	   latch	  = false;
		const bool affordable = jkx::SpecificPowerAvailableMP( academy, fp::Push, 1, 19 + correction, false );
		first				  = jkx::SpecificPowerPressMP( academy, false, fp::Push, affordable, latch );
		second				  = jkx::SpecificPowerPressMP( academy, false, fp::Push, true, latch );
		if ( first != ( correction == 1 ) || first == second || !latch ) {
			return false;
		}
	}
	bool held = jkx::ForceCommandMatchesMP( 42, 3, 1, 42, 3, 1 ) && first;
	return held && !jkx::SpecificPowerPressMP( academy, false, fp::Pull, true, held ) &&
		   !jkx::SpecificPowerPressMP( academy, false, -1, false, held ) &&
		   jkx::SpecificPowerPressMP( academy, false, fp::Pull, true, held );
}

static_assert( ForceReplayTestMP( false ) && ForceReplayTestMP( true ) );
static_assert( !jkx::ForceCommandMatchesMP( 298, 3, 1, 42, 3, 1 ) );
static_assert( !jkx::ForceCommandMatchesMP( 42, 4, 1, 42, 3, 1 ) );
static_assert( !jkx::ForceCommandMatchesMP( 42, 3, 0, 42, 3, 1 ) );

constexpr bool SelectedHandAckMP( bool accepted ) {
	jkx::weaponHandMP_t hand;
	hand.Hold( 100, 200, false );
	hand.selectedFrame = 42;
	hand.start		   = 100;
	hand.Reconcile( 12, 0, false, 41 );
	if ( !hand.pending || hand.selectedFrame != 42 ) {
		return false;
	}
	hand.Reconcile( 12, accepted ? 500 : 0, accepted, 42 );
	return hand.pending == accepted && hand.selectedFrame == -1 && hand.remaining == ( accepted ? 100 : 0 );
}

static_assert( SelectedHandAckMP( false ) && SelectedHandAckMP( true ) );
