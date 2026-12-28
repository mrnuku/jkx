// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// CG_RunRocketLocking clears the current target on release, but leaves
// the last sighting time in place. Changing a live target is immediate.
constexpr bool RocketAcquireSP( int now, int lastSeen ) {
	return now - lastSeen > 500;
}

// CG_ScanForRocketLock tests the wedge count BEFORE moving the start
// timestamp forward by this frame. Cap a full lock only on the first
// miss, then let its clock run again once the half-second slack ends.
constexpr int RocketMissSP( int elapsed, int frame, int lost, bool &temporary ) {
	const int before = elapsed + frame;
	if ( before < 1200 && lost > 500 ) {
		return -1;
	}
	int dwell = lost <= 500 ? elapsed : before;
	if ( !temporary && before >= 1200 ) {
		temporary = true;
		if ( dwell > 1200 ) {
			dwell = 1200;
		}
	}
	return dwell > 2000 ? -1 : dwell;
}
}
