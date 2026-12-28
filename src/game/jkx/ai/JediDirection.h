// Copyright (C) 2026 JKX
#pragma once

#include "JediTactics.h"

namespace jkx {

// The command tests use raw yaw comparisons, even across the 360 degree seam.
constexpr int JediStrafeCommand( float desired, float yaw, bool left, bool right ) {
	return left ? ( desired > yaw + 60.0f ? 0 : -127 ) : ( right && desired >= yaw - 60.0f ? 127 : 0 );
}

template<class Random>
constexpr int JediForwardCommand( Random &random, int now, int request, int &forward, int &back, int &none,
								  bool allowForward = true, int *lastForward = nullptr, int *lastBack = nullptr ) {
	return JediAxisCommand( random, now, request, forward, back, none, allowForward, lastForward, lastBack, false );
}

} // namespace jkx
