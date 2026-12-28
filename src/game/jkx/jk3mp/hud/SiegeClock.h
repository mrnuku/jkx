// Copyright (C) 2026 JKX
#pragma once
#include "../SiegeRound.h"

namespace jkx {
// CG_DrawSiegeTimer prefers team one when both sides have a Timed key.
// The server still enforces team two's limit in InitSiegeMode.
constexpr int SiegeDisplayLimitJK3MP( int first, int second, int overrideTime, int roundLimit ) {
	return first > 0 && second > 0 ? SiegeLimitJK3MP( first, overrideTime > 0, overrideTime ) : roundLimit;
}

// CG_DrawSiegeTimer counts up only while setting the first time to beat.
constexpr int SiegeClockSecondsJK3MP( int elapsed, int limit, bool swap, int overrideTime, int wave ) {
	if ( wave >= 0 ) {
		return wave / 1000;
	}
	if ( limit <= 0 ) {
		return -1;
	}
	const int passed = elapsed < 0 ? 0 : elapsed > limit ? limit : elapsed;
	return ( swap && !overrideTime ? passed : limit - passed ) / 1000;
}
}
