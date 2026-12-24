#pragma once

namespace jkx {

// SpeederNPC sets VEH_ARMORLOW once. A later repair never clears it.
constexpr bool SpeederSmokeJK3SP( bool low, int armor, int maximum ) {
	return low || ( maximum > 0 && armor <= maximum / 3 );
}

constexpr bool VehicleLoopDueJK3SP( int now, int next ) {
	return !next || next < now;
}

constexpr bool VehicleSmokeDueJK3SP( int now, int next, int choice ) {
	return next <= now && choice == 0;
}

} // namespace jkx
