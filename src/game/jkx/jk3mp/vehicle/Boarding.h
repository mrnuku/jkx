// Copyright (C) 2026 JKX
#pragma once
#include "../../jk3/vehicle/Boarding.h"

namespace jkx {
// PM_VehicleViewAngles leaves a zero pair alone and skips an axis if
// either bound is -1. A passenger does not inherit the pilot's limits.
constexpr float PilotPitchJK3MP( bool pilot, float limit, float pitch ) {
	if ( !pilot || limit <= 0.0f || limit == 1.0f ) {
		return pitch;
	}
	return pitch > limit ? limit : pitch < -limit ? -limit : pitch;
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
} // namespace jkx
