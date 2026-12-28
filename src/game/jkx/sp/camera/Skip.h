// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// ClientCinematicThink consumes the rising USE edge. Holding the key
// through a camera cut must not toggle the accelerated pass off again.
constexpr bool CameraUseSP( bool pressed, bool previous, bool skipping, bool cleanup ) {
	return pressed && !previous && ( skipping || !cleanup );
}

// G_StopCinematicSkip returns the script clock to normal. Q4 also lets
// the user change the clock independently of the active sequence.
constexpr bool ResetSkipClockSP( bool skipping, float scriptScale, float current ) {
	return skipping && scriptScale > 0.0f && scriptScale != 1.0f && scriptScale == current;
}
}
