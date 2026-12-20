#pragma once

namespace jkx {

constexpr bool EWebUseReady( int now, int debounce, bool weaponBusy, bool handBusy, bool mounted ) {
	return debounce <= now && !weaponBusy && !handBusy && !mounted;
}

constexpr float EWebTurn( float delta ) {
	return delta > 4 ? 4 : delta < -4 ? -4 : delta;
}

constexpr bool EWebFireReady( int now, int readyTime, int nextShot ) {
	return readyTime < now && nextShot < now;
}

constexpr int EWebStrafe( float distance, float yawDelta ) {
	return distance <= 1.0f ? 0 : yawDelta > 0.0f ? -1 : 1;
}

constexpr int EWebHealth( int retained ) {
	return retained > 0 ? retained : 200;
}

}
