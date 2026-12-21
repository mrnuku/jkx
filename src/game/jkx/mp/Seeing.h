#pragma once

namespace jkx {
constexpr int seeingImpulse = 49;

constexpr int SeeingDuration( int rank ) {
	return rank >= 1 && rank <= 3 ? 10000 * rank : 0;
}

constexpr bool ForceSeeingJK3MP( int rank, int now, int &energy, int &until, int cancelTime = -1 ) {
	const int duration = SeeingDuration( rank );
	if ( !duration ) {
		return false;
	}
	if ( until && until >= now ) {
		if ( now <= ( cancelTime >= 0 ? cancelTime : until - duration + 1500 ) ) {
			return false;
		}
		until = 0;
		return true;
	}
	if ( energy < 20 ) {
		return false;
	}
	energy -= 20;
	until = now + duration;
	return true;
}
}
