// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Both campaign renderers use a quarter of the snapshot fraction. The
// native campaign animator consumes a complete simulation step.
constexpr float DroidHeadYawSP( float previous, float desired, bool smoothing ) {
	return smoothing ? previous + ( desired - previous ) * 0.25f : desired;
}

constexpr bool DroidEyeMoves( bool arena, bool gonk, bool r5, bool patrol, bool run ) {
	// R2D2_PartsMove draws the angles and schedules eyeDelay even without
	// a lens. Only arena patrol explicitly skips the R5, never Droid_Run.
	return run || ( patrol && !gonk && !( arena && r5 ) );
}

constexpr bool AcceptDroidPoseJK3MP( int time, int last, int bits, bool headOff ) {
	return !headOff && time >= last && bits == 64;
}
}
