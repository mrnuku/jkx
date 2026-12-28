// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// A replay may touch the same item before the original command gets
// acknowledged. Only the server can take it out of the pickup pool.
struct itemPrediction_t {
	int	 life;
	int	 contact;
	int	 lastTouch;
	bool presented;
	bool denied;
	bool weaponApplied;

	constexpr bool Pending( int processed ) const {
		return !denied && processed < contact;
	}

	constexpr bool ApplyWeapon( ) {
		if ( denied || weaponApplied ) {
			return false;
		}
		weaponApplied = true;
		return true;
	}

	constexpr bool Present( int now, bool newFrame ) {
		if ( now < contact || denied ) {
			return false;
		}
		if ( now > lastTouch ) {
			lastTouch = now;
		}
		if ( presented || !newFrame ) {
			return false;
		}
		presented = true;
		return true;
	}
};

constexpr bool PredictTouchMP( bool academy, bool dropped, bool enabled, int command, int processed ) {
	// Academy uses brokenLimbs on dropped items to exclude speculative pickup.
	return enabled && !( academy && dropped ) && command > processed;
}
}
