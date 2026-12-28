// Copyright (C) 2026 JKX
#pragma once
#include "../GameVariant.h"

namespace jkx {
// EjectAll compiles direct rider damage only in the arena game.
constexpr bool KillEjectedRiderJK3( bool multiplayer, bool immediate, bool killRiderOnDeath ) {
	return multiplayer && ( immediate || killRiderOnDeath );
}

// PM_VehicleViewAngles leaves a zero pair alone and skips an axis if
// either bound is -1. A passenger does not inherit the pilot's limits.
constexpr float PilotPitchJK3MP( bool pilot, float limit, float pitch ) {
	if ( !pilot || limit <= 0.0f || limit == 1.0f ) {
		return pitch;
	}
	return pitch > limit ? limit : pitch < -limit ? -limit : pitch;
}

// Native Drive checks orientation first. AddDriver still owns seat occupancy.
constexpr bool CanBoardDriverSeat( int position, bool eligibleDriver, int riderHealth, int vehicleHealth,
								   bool inactive ) {
	return position == 0 && eligibleDriver && riderHealth > 0 && vehicleHealth > 0 && !inactive;
}

// The board lock belongs to the vehicle. An already seated fighter
// passenger cannot bypass it by taking a different position.
constexpr bool BoardingBusyJK3( int now, int until, bool bucking ) {
	return bucking || now < until;
}

enum class ejectSide_t {
	Left,
	Right,
	Front,
	Rear,
	Top
};

// VEH_TryEject's bottom case supplies no vector. Wrap to left after top.
constexpr ejectSide_t EjectSideJK3( ejectSide_t first, int attempt ) {
	return static_cast<ejectSide_t>( ( int( first ) + attempt ) % 5 );
}

constexpr ejectSide_t EjectRollJK3MP( int forward, int right ) {
	return right > 0	 ? ejectSide_t::Right
		   : right < 0	 ? ejectSide_t::Left
		   : forward > 0 ? ejectSide_t::Front
						 : ejectSide_t::Rear;
}

// PM_VehicleWeaponAnimate is the arena pilot override, independent of
// the campaign's walk threshold, bank poses and turbo deadline.
constexpr const char *RiderPoseJK3MP( bool animal, float speed, float maximum ) {
	if ( speed < 0 ) {
		return animal ? "BOTH_VT_WALK_REV" : "BOTH_VS_REV";
	}
	if ( !animal ) {
		return "BOTH_VS_IDLE";
	}
	return speed <= 0 ? "BOTH_VT_IDLE" : speed > maximum ? "BOTH_VT_TURBO" : "BOTH_VT_RUN_FWD";
}

// A respawn can reuse the same entity and bind while the previous seat snapshot is still current.
constexpr bool CanResolveMountMP( int expectedSpawnId, int expectedLife, int spawnId, int life, bool sameInstance,
								  bool stale, bool alive, bool spectating ) {
	return expectedSpawnId != 0 && expectedSpawnId == spawnId && expectedLife == life && sameInstance && !stale &&
		   alive && !spectating;
}

// A hidden passenger shares the attachment, never the pilot's controls.
constexpr bool PilotCommandJK3MP( bool currentLife, int position, bool bound, bool currentInput ) {
	return currentLife && position == 0 && bound && currentInput;
}

constexpr bool ImmediateCrewDeathJK3MP( int explosionDelay, bool hidden, bool droid ) {
	return !explosionDelay && ( hidden || droid );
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

// AnimalNPC::AnimateVehicle and SpeederNPC::AnimateRiders use the
// ordinary transition unless the new pilot is throwing the old one.
constexpr int BoardingBlendJK3SP( int transfer ) {
	return transfer ? 0 : 300;
}

constexpr int ATSTMuzzle( float horizontalSquared, bool blaster, bool charger, bool alternate ) {
	if ( horizontalSquared <= 640.0f * 640.0f ) {
		return 1;
	}
	return charger && ( alternate || !blaster ) ? 4 : blaster ? 3 : 0;
}
} // namespace jkx
