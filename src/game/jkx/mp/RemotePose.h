// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Only a previously predicted remote frame can contribute a decay error.
constexpr int RemoteResetFrameMP( int frame, bool local ) {
	return local ? frame : frame - 1;
}

// Q4 presents the most recent snapshot immediately. For follow playback
// keep one interval of history, clamping replay tics to that interval.
constexpr float RemotePoseFractionMP( int previous, int current, int elapsed ) {
	return current <= previous || elapsed >= current - previous ? 1.0f
		   : elapsed <= 0										? 0.0f
																: float( elapsed ) / float( current - previous );
}

constexpr int RemoteBobMP( int previous, int current, float fraction ) {
	return ( previous + int( ( ( current - previous ) & 255 ) * fraction ) ) & 255;
}

constexpr bool RemotePoseCutMP( bool changedView, bool changedLife, bool changedInstance, int interval,
								float distanceSquared, bool changedFacing ) {
	// No EF_TELEPORT_BIT on the native wire. Retain the SDK's 64-unit
	// discontinuity guard and catch short transfers with a new server yaw.
	return changedView || changedLife || changedInstance || interval <= 0 || distanceSquared > 64.0f * 64.0f ||
		   changedFacing;
}

} // namespace jkx
