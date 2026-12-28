// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// SpeederNPC sets VEH_ARMORLOW once. A later repair never clears it.
constexpr bool SpeederSmokeJK3SP( bool low, int armor, int maximum ) {
	return low || ( maximum > 0 && armor <= maximum / 3 );
}

constexpr bool VehicleLoopDueJK3SP( int now, int next ) {
	return !next || next < now;
}

// ScheduleLoopedEffect starts the bolt immediately, then AddLoopedEffects
// waits until the clock passes the repeat deadline. The scheduler defers
// the actual relative birth until a fresh bolt matrix is available.
constexpr bool BurnerBirthJK3SP( int now, int delay, bool throttle, int &next, int &pending ) {
	const bool birth = pending >= 0 && pending < now;
	if ( birth ) {
		pending = -1;
	}
	if ( !throttle ) {
		// StopEffect removes the loop, not births already in the queue.
		next = 0;
	} else if ( VehicleLoopDueJK3SP( now, next ) ) {
		next	= now + delay;
		pending = now;
	}
	return birth;
}

constexpr bool VehicleSmokeDueJK3SP( int now, int next, int choice ) {
	return next <= now && choice == 0;
}

} // namespace jkx
