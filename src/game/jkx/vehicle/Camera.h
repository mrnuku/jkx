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

constexpr int SeatElapsedJK3( int now, int last, int rider, int previous ) {
	return rider != previous || last <= 0 || last > now ? -1 : now - last;
}

// CG_OffsetThirdPersonView stores the final lateral shift in cameraCurLoc.
// Carry it once to the next damped frame. Repeated queries in a single
// prediction tick start from the clipped eye before this tick's shift.
constexpr bool SeatCarryLateralJK3( int elapsed, float damping ) {
	return elapsed > 0 && damping < 1.0f;
}

constexpr float SeatPitchLimitJK3( bool arena, bool reset ) {
	return arena && !reset ? 80.0f : 89.0f;
}

constexpr float SeatHeight( float pitch, bool legacy ) {
	const float top	   = legacy ? 300.0f : 130.0f;
	const float bottom = legacy ? 0.0f : -170.0f;
	// Both walkers have a distinct level-view position. Do not interpolate through zero.
	if ( pitch == 0 ) {
		return legacy ? 200.0f : 30.0f;
	}
	const float height = top - pitch * 10;
	return pitch < 0 ? top : height < bottom ? bottom : height;
}

constexpr float StrafeRangeJK3MP( float range, float strafe ) {
	return range + ( strafe < 0 ? -strafe : strafe ) * 100;
}

constexpr float StrafeOffsetJK3MP( float lateral, float strafe ) {
	return lateral - strafe * 80;
}

// CG_OffsetFighterView uses AngleVectors' right vector. Ordinary chase
// and G_EstimateCamPos both use AnglesToAxis' left vector instead.
constexpr float SeatLeftOffsetJK3MP( float lateral, bool freeFlight ) {
	return freeFlight ? -lateral : lateral;
}

constexpr float PullbackJK3SP( float range, float distance, float dot ) {
	return distance > range && distance < 400 && dot < -0.5f ? distance : range;
}
}
