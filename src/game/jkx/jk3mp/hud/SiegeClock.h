#pragma once

namespace jkx {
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
