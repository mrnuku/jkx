// Copyright (C) 2026 JKX
#pragma once

#include "../movement/Trajectory.h"

namespace jkx {

// Both native item bodies advance position before applying the gravity
// impulse. Aim that sweep at the new parabola, including the displacement
// back to trTime when a script changes world gravity during the flight.
template<class T> constexpr T ItemSweepBiasSP( const T &gravity, const T &change, float age, float step ) {
	return ( GravityOffset( change, age ) + GravityOffset( gravity, step ) ) / step;
}

}
