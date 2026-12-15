#pragma once
#include "../GameVariant.h"

namespace jkx {
// Native Drive checks orientation first. AddDriver still owns seat occupancy.
constexpr bool CanBoardDriverSeat( int position, bool eligibleDriver, int riderHealth, int vehicleHealth,
								   bool inactive ) {
	return position == 0 && eligibleDriver && riderHealth > 0 && vehicleHealth > 0 && !inactive;
}

constexpr gameVariant_t VehicleVariant( gameTitle_t mission, gameTitle_t vehicle, bool multiplayer ) {
	return GameVariant( EffectiveTitle( mission, vehicle ), multiplayer );
}

constexpr int ATSTMuzzle( float horizontalSquared, bool blaster, bool charger, bool alternate ) {
	if ( horizontalSquared <= 640.0f * 640.0f ) {
		return 1;
	}
	return charger && ( alternate || !blaster ) ? 4 : blaster ? 3 : 0;
}
} // namespace jkx
