#pragma once

namespace jkx {

// Level three needs twice the reserve to start, but still spends only 30.
constexpr int GripReserveMP( int rank ) {
	return rank == 3 ? 60 : 30;
}

constexpr bool GripGaspMP( int rank, int elapsed, bool alive ) {
	return alive && rank > 1 && elapsed > 500;
}

constexpr bool GripSoundDueMP( int until, int now, int &deadline ) {
	if ( until <= now || deadline >= now ) {
		return false;
	}
	deadline = now + 1000;
	return true;
}

constexpr int LightningDamageMP( bool academy, bool melee, int rank, int damage ) {
	return academy && melee && rank == 3 ? 2 * damage : damage;
}

} // namespace jkx
