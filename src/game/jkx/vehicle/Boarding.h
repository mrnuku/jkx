#pragma once
#include "../GameVariant.h"

namespace jkx {
// Native Drive checks orientation first. AddDriver still owns seat occupancy.
constexpr bool CanBoardDriverSeat( int position, bool eligibleDriver, int riderHealth, int vehicleHealth,
								   bool inactive ) {
	return position == 0 && eligibleDriver && riderHealth > 0 && vehicleHealth > 0 && !inactive;
}

// A respawn can reuse the same entity and bind while the previous seat snapshot is still current.
constexpr bool CanResolveMountMP( int expectedSpawnId, int expectedLife, int spawnId, int life, bool sameInstance,
								  bool stale, bool alive, bool spectating ) {
	return expectedSpawnId != 0 && expectedSpawnId == spawnId && expectedLife == life && sameInstance && !stale &&
		   alive && !spectating;
}

constexpr bool ReboardBlockedJK3( bool legacy, bool transfer, int now, int reboardAfter ) {
	return !legacy && !transfer && now < reboardAfter;
}

constexpr gameVariant_t VehicleVariant( gameTitle_t mission, gameTitle_t vehicle, bool multiplayer ) {
	return GameVariant( EffectiveTitle( mission, vehicle ), multiplayer );
}

// G_ValidateBoard uses the right vector. Q4 axis 1 points left.
constexpr const char *BoardingAnimJK3( bool animal, float rightDot ) {
	if ( rightDot >= 0.5f ) {
		return animal ? "BOTH_VT_MOUNT_R" : "BOTH_VS_MOUNT_R";
	}
	if ( rightDot <= -0.5f ) {
		return animal ? "BOTH_VT_MOUNT_L" : "BOTH_VS_MOUNT_L";
	}
	return animal ? "BOTH_VT_MOUNT_B" : "BOTH_VS_MOUNTJUMP_L";
}

constexpr int BoardingDurationJK3( bool animal, int length ) {
	return length * ( animal ? 7 : 4 ) / 10;
}

constexpr int ATSTMuzzle( float horizontalSquared, bool blaster, bool charger, bool alternate ) {
	if ( horizontalSquared <= 640.0f * 640.0f ) {
		return 1;
	}
	return charger && ( alternate || !blaster ) ? 4 : blaster ? 3 : 0;
}
} // namespace jkx
