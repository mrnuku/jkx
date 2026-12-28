// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// PM_DoChargedWeapons retains a target for 500 ms. CG_DrawRocketLocking
// fills eight wedges, but WP_FireRocket needs ten before guiding.
struct rocketLock_t {
	static constexpr int wedge	  = 75;
	static constexpr int feedback = 8 * wedge;
	static constexpr int guidance = 10 * wedge;

	// PM_RocketLock tests the ordinal PW_CLOAKED (11) against the packed
	// powerup mask. Of the available arena powers, PW_PULL (bit 3) matches.
	// Actual cloak only breaks guidance in rocketThink after launch.
	static constexpr bool BreakLockJK3MP( bool pull, int until, int now ) {
		return pull && until > 0 && until >= now;
	}

	static constexpr bool IgnoreTarget( bool notarget, bool academyMP, bool cloakOwned ) {
		return notarget && !( academyMP && cloakOwned );
	}

	static constexpr int Wedges( int elapsed, bool siege ) {
		const int count = elapsed / ( siege ? 2 * wedge : wedge );
		return count < 0 ? 0 : count > 8 ? 8 : count;
	}

	static constexpr int NPCSide( bool explicitTeam, int team, int owner, int ally, int noDamage ) {
		return explicitTeam ? team : owner ? owner : ally ? ally : noDamage;
	}

	static constexpr int VehicleWedges( int elapsed, int duration ) {
		return duration <= 0 || elapsed * 16.0f >= 8.0f * duration ? 8
			   : elapsed <= 0									   ? 0
																   : static_cast<int>( elapsed * 16.0f / duration );
	}

	static constexpr float Size( float distance, float zoomDelta ) {
		const float range = distance / 1024.0f - zoomDelta / 80.0f;
		const float scale = range >= 1 ? 0 : range <= 0 ? 1 : 1 - range;
		return scale * scale * 32 + 6;
	}

	static constexpr bool Guided( int elapsed, bool siege ) {
		return elapsed >= ( siege ? 2 * guidance : guidance );
	}

	// Outcast freezes on any non-client. Academy treats a world hit
	// as an entity below ENTITYNUM_NONE. Only a clear ray freezes it.
	static constexpr bool FreezeWedges( bool academy, bool clearRay ) {
		return !academy || clearRay;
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
