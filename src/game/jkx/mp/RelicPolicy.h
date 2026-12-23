#pragma once

namespace jkx {
constexpr int RelicReturnTimeMP( int power, int now ) {
	return now + ( power < 0 ? 20000 : 30000 );
}

constexpr bool OlderHolocronMP( int time, int power, int firstTime, int firstPower ) {
	// HolocronTouch scans powers in enum order, including same-frame pickups.
	return time < firstTime || ( time == firstTime && power < firstPower );
}

constexpr bool CanTakeHolocronMP( int mask, int power, bool excluded, int until, int now ) {
	return power >= 0 && power < 18 && !( mask & ( 1 << power ) ) && ( !excluded || now >= until );
}
}
