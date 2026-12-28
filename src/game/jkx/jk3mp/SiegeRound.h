// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// InitSiegeMode reads team two first. A second Timed key cannot
// displace the countdown already owned by that team.
constexpr int SiegeTimedSideJK3MP( int first, int second ) {
	return second > 0 ? 2 : first > 0 ? 1 : 0;
}

constexpr int SiegeLimitJK3MP( int seconds, bool beatTime, int previous ) {
	return seconds <= 0 || seconds > 2147483 ? 0 : beatTime && previous > 0 ? previous : seconds * 1000;
}

constexpr int SiegeTimeoutWinnerJK3MP( int timedSide, int limit, int elapsed ) {
	return timedSide && limit > 0 && elapsed > limit ? 3 - timedSide : 0;
}

// A first-frame capture still has to give the other side a clock.
constexpr int SiegeWinningTimeJK3MP( int elapsed ) {
	return elapsed < 1 ? 1 : elapsed;
}

constexpr bool SiegeReplayJK3MP( bool enabled, int limit, bool second, bool roundTarget ) {
	return enabled && limit > 0 && !second && roundTarget;
}
}
