// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// G_PlayerGuiltDeath and a scripted mission failure are different events.
// Only the explicit failure bypasses the normal one-second death delay.
constexpr bool ShowResultSP( int now, int deadline, bool dead, bool forced, bool paused, bool blockedMenu ) {
	return !paused && !blockedMenu && ( forced || ( dead && deadline < now ) );
}

// CG_MissionFailed positions the top of each line in the 640x480 view.
// The bottom reload instruction has its own small font and cyan ink.
struct failureLineJK2_t {
	float y;
	float scale;
	bool  smallFont;
};

constexpr failureLineJK2_t failureHeadingJK2 = { 230, 1.2f, false };
constexpr failureLineJK2_t failureReasonJK2	 = { 260, 1.2f, false };
constexpr failureLineJK2_t failureReloadJK2	 = { 450, 1.f, true };

// missionfailed.menu has three missionselect items sharing the last row.
// Only the matching tier's showCvar can expose one of them.
constexpr int FailureRowsJK3( bool selection ) {
	return selection ? 4 : 3;
}

constexpr int FailureRowYJK3( int index ) {
	return 380 + 20 * index;
}

// missionfailed.menu only exposes the fourth row during a selectable tier.
// The explanatory caption below the choices is never an action.
constexpr int FailureHitJK3( int x, int y, bool selection ) {
	return x >= 170 && x < 470 && y >= FailureRowYJK3( 0 ) && y < FailureRowYJK3( FailureRowsJK3( selection ) )
			   ? ( y - FailureRowYJK3( 0 ) ) / ( FailureRowYJK3( 1 ) - FailureRowYJK3( 0 ) )
			   : -1;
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
