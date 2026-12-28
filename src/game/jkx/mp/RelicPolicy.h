// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// HolocronThink remembers one denied entity on the player. A second
// replacement supersedes the first, even if both occur in five seconds.
struct holocronTouchMP_t {
	int spawnId = 0;
	int until	= 0;

	constexpr void Replaced( int id, int now ) {
		spawnId = id;
		until	= now + 5000;
	}
};

constexpr bool ReturnHolocronMP( int power, bool fallingToDeath, bool alive ) {
	return power >= 0 && fallingToDeath && alive;
}

constexpr int RelicReturnTimeMP( int power, int now ) {
	return now + ( power < 0 ? 20000 : 30000 );
}

constexpr bool ReplaceHolocronMP( int mask, int limit ) {
	if ( limit == 0 ) {
		return false;
	}
	int count = 0;
	for ( int bits = mask; bits; bits &= bits - 1 ) {
		++count;
	}
	return count >= limit;
}

constexpr bool OlderHolocronMP( int time, int power, int firstTime, int firstPower ) {
	// HolocronTouch scans powers in enum order, including same-frame pickups.
	return time < firstTime || ( time == firstTime && power < firstPower );
}

constexpr bool CanTakeHolocronMP( int mask, int power, bool excluded, int until, int now ) {
	return power >= 0 && power < 18 && !( mask & ( 1 << power ) ) && ( !excluded || now >= until );
}
}
