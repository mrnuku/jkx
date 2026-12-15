#pragma once

namespace jkx {
// PM_DoChargedWeapons retains a target for 500 ms. CG_DrawRocketLocking
// fills eight wedges, but WP_FireRocket needs ten before guiding.
struct rocketLock_t {
	static constexpr int wedge	  = 75;
	static constexpr int feedback = 8 * wedge;
	static constexpr int guidance = 10 * wedge;

	static bool Retain( int now, int lastSeen ) {
		return now - lastSeen <= 500;
	}
};

// PM_Weapon and thermalDetonatorExplode (JK2MP).
struct thermalRule_t {
	static constexpr int fuse	 = 3000;
	static constexpr int warning = 500;

	static bool Release( int heldMsec ) {
		return heldMsec > 5000;
	}
};
}
