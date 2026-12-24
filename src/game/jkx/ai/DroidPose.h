#pragma once

namespace jkx {

// Both campaign renderers use a quarter of the snapshot fraction. The
// native campaign animator consumes a complete simulation step.
constexpr float DroidHeadYawSP( float previous, float desired, bool smoothing ) {
	return smoothing ? previous + ( desired - previous ) * 0.25f : desired;
}

constexpr bool DroidEyeMoves( bool r2, bool patrol, bool run ) {
	// R5 shares R2's skeleton but its dome has no lens geometry.
	return r2 && ( patrol || run );
}

constexpr bool AcceptDroidPoseJK3MP( int time, int last, int bits, bool headOff ) {
	return !headOff && time >= last && bits == 64;
}
}
