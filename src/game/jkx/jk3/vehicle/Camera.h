// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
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

constexpr float StrafeRangeJK3MP( float range, float strafe ) {
	return range + ( strafe < 0 ? -strafe : strafe ) * 100;
}

// CG_OffsetFighterView uses AngleVectors' right vector. Ordinary chase
// and G_EstimateCamPos both use AnglesToAxis' left vector instead.
constexpr float SeatLeftOffsetJK3MP( float lateral, bool freeFlight ) {
	return freeFlight ? -lateral : lateral;
}
} // namespace jkx
