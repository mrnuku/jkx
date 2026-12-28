// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr int LockPushHitsMP( int rank ) {
	return rank >= 1 && rank <= 3 ? rank * 2 : 0;
}

// Academy g_active counts the attack edge once, then spends the bank
// on consecutive simulation frames, even after the button is released.
constexpr int LockTapJK3MP( int style, int rageRank, bool weakened, int primaryBonus, int secondaryBonus ) {
	int hits = 0;
	if ( rageRank > 0 ) {
		hits = 1 + rageRank;
	} else if ( style == 1 ) {
		hits = 1;
	} else if ( style == 3 || style == 4 ) {
		hits = 3;
	} else if ( style == 2 || ( style >= 5 && style <= 7 ) ) {
		hits = 2;
	}
	return hits - int( weakened ) + primaryBonus + secondaryBonus;
}

constexpr int BankLockTapJK3MP( int hits, int tap, bool randomEnabled, int bonus ) {
	// Raven clamps negative hilt bonuses only inside the random branch.
	const int total = hits + tap + bonus;
	return randomEnabled && total < 0 ? 0 : total;
}

constexpr int LockPressureJK3MP( int &hits, int offense ) {
	if ( hits <= 0 ) {
		return -1;
	}
	--hits;
	return offense + 1;
}

// Reconstruct only our own motion since the last authoritative frame.
// The server owns the opposing taps, random bonus, and break selection.
constexpr int PredictLockFrameJK3MP( bool increment, int frames, int frame, int hits, int offense, int tap,
									 const int *taps, int count, int now, int deadline, int snapshot, int tick,
									 int pushTime, int pushHits, bool randomEnabled ) {
	if ( tick <= 0 || frames < 2 ) {
		return frame;
	}
	int edge = 0;
	for ( int time = snapshot + tick; time <= now && time < deadline; time += tick ) {
		if ( time == pushTime ) {
			hits += pushHits;
		}
		while ( edge < count && taps[ edge ] <= time ) {
			hits = BankLockTapJK3MP( hits, tap, randomEnabled, 0 );
			++edge;
		}
		const int pressure = LockPressureJK3MP( hits, offense );
		if ( pressure > 0 ) {
			frame += increment ? pressure : -pressure;
			if ( frame <= 0 || frame >= frames ) {
				return increment ? frames - 1 : 1;
			}
		}
	}
	return frame;
}

}
