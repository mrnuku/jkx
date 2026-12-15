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
} // namespace jkx
