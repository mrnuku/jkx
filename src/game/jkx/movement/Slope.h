// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// PM_FootSlopeTrace measures the left sole relative to the right.
// Keep Raven's contiguous L1..L5,R1..R5 ordering for side changes.
constexpr int FootSlopePose( float difference ) {
	for ( int level = 5; level > 0; --level ) {
		if ( difference >= 4 * level ) {
			return level;
		}
		if ( difference <= -4 * level ) {
			return level + 5;
		}
	}
	return 0;
}

struct slopePose_t {
	int pose;
	int recalcTime;
};

constexpr slopePose_t AdjustStandAnimForSlope( int current, int target, int now, int recalcTime, bool academyMP ) {
	if ( !target || current == target ) {
		return { target, recalcTime };
	}
	if ( !current ) {
		return { target > 5 ? 6 : 1, now + 100 };
	}
	// In SP the incremented legsAnim local is discarded when the timer
	// expires. PM_SetAnim receives the full destination. Academy MP does
	// the reverse: it steps once on expiry and snaps while still gated.
	if ( recalcTime < now ) {
		const int step = current + ( target > current ? 1 : -1 );
		return { academyMP ? step : target, now + 100 };
	}
	return { academyMP ? target : current, recalcTime };
}

// With no lateral input PM_Footsteps waits for the actor to stop
// coasting before it attempts any return from a slope.
constexpr bool SlopeTransitionMP( bool moving, float speedSquared, bool grounded, bool crouched ) {
	return grounded && !crouched && ( moving || speedSquared < 25.0f );
}

constexpr slopePose_t LegsSlopeBackTransition( int current, int now, int recalcTime ) {
	if ( current <= 1 || current == 6 ) {
		return { 0, recalcTime };
	}
	return recalcTime < now ? slopePose_t{ current - 1, now + 8 } : slopePose_t{ current, recalcTime };
}
}
