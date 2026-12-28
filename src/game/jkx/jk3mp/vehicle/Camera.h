// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// CG_PredictPlayerState bolts non-pilots to the interpolated hull. The
// hidden passenger seats have no independently controlled turret view.
constexpr bool SeatHullAnglesJK3MP( bool freeFlight, int position, bool hiddenFighter ) {
	return freeFlight || ( position > 0 && hiddenFighter );
}

// CG_UpdateThirdPersonCameraDamp chooses a tight camera for vehicles
// inside the nonzero cvar branch. Zero holds the eye until a reset.
constexpr float SeatDampingJK3MP( float setting, bool hyperspace ) {
	return hyperspace || setting != 0.0f ? 1.0f : 0.0f;
}

constexpr float StrafeOffsetJK3MP( float lateral, float strafe ) {
	return lateral - strafe * 80;
}
} // namespace jkx
