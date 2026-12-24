#pragma once

namespace jkx {
// G_PlayerGuiltDeath and a scripted mission failure are different events.
// Only the explicit failure bypasses the normal one-second death delay.
constexpr bool ShowResultSP( int now, int deadline, bool dead, bool forced, bool paused, bool blockedMenu ) {
	return !paused && !blockedMenu && ( forced || ( dead && deadline < now ) );
}

constexpr float MissionAccuracyJK2( int shots, int hits ) {
	return shots > 0 ? 100.f * hits / shots : 0.f;
}

constexpr int FavoriteWeaponJK2( const int *scores, int count ) {
	int best = 0;
	for ( int i = 1; i < count; ++i ) {
		if ( scores[ i ] > scores[ best ] ) {
			best = i;
		}
	}
	return best;
}
} // namespace jkx
