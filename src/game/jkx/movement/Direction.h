// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// PM_SetMovementDir uses command signs even for small analog inputs.
// On release ease a pure strafe one octant forward so the player does
// not come to a stop with the legs turned all the way to the side.
constexpr int SetMovementDir( int previous, int forward, int right ) {
	if ( forward > 0 ) {
		return right < 0 ? 1 : right > 0 ? 7 : 0;
	}
	if ( forward < 0 ) {
		return right < 0 ? 3 : right > 0 ? 5 : 4;
	}
	if ( right != 0 ) {
		return right < 0 ? 2 : 6;
	}
	return previous == 2 ? 1 : previous == 6 ? 7 : previous;
}

// PMF_BACKWARDS_RUN survives a neutral command independently of the
// strafe correction. The campaigns use this latch for leg yaw.
constexpr bool LegsForward( bool previous, int forward, int right ) {
	return forward || right ? forward >= 0 : previous;
}
}
