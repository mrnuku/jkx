// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Both releases wait out tied scores before checking the clock. Academy
// lets a timed Duel compare vitality, and Power Duel has its own end rule.
constexpr bool WaitOnTieMP( bool academy, bool timedDuel, bool powerDuel, int playing, bool tied ) {
	return playing >= 2 && tied && !( academy && ( timedDuel || powerDuel ) );
}

constexpr int IntermissionQueuedMP( int now ) {
	return now + 1000;
}

// Zero means the review has no deadline. The ten-second countdown begins
// on the first poll after the grace period, even if a player pressed early.
constexpr int IntermissionDeadlineMP( int now, int start, int humans, int ready, bool nextRound, bool skipWait,
									  int &firstReady ) {
	if ( nextRound ) {
		return start + 4001;
	}
	if ( now < start + 5000 ) {
		return 0;
	}
	if ( skipWait || ( ready > 0 && ready == humans ) ) {
		return now;
	}
	if ( !ready ) {
		firstReady = 0;
		return 0;
	}
	if ( !firstReady ) {
		firstReady = now;
	}
	return firstReady + 10000;
}
}
