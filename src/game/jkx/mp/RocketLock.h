#pragma once

namespace jkx {
// PM_DoChargedWeapons retains a target for 500 ms. CG_DrawRocketLocking
// fills eight wedges, but WP_FireRocket needs ten before guiding.
struct rocketLock_t {
	static constexpr int wedge	  = 75;
	static constexpr int feedback = 8 * wedge;
	static constexpr int guidance = 10 * wedge;

	static constexpr int Wedges( int elapsed, bool siege ) {
		const int count = elapsed / ( siege ? 2 * wedge : wedge );
		return count < 0 ? 0 : count > 8 ? 8 : count;
	}

	static constexpr bool Guided( int elapsed, bool siege ) {
		return elapsed >= ( siege ? 2 * guidance : guidance );
	}

	static constexpr bool Retain( int now, int lastSeen ) {
		return now - lastSeen <= 500;
	}

	// PM_RocketLock refreshes the same target even after a long command gap.
	// Only replacement and loss wait for the half-second grace to expire.
	static constexpr bool Replace( bool locked, bool same, int now, int lastSeen ) {
		return !locked || ( !same && !Retain( now, lastSeen ) );
	}
};
}
