#pragma once

namespace jkx {
// BG_EvaluateTrajectoryDelta samples the requested contact time, which
// can precede the current origin after a push. Do not clamp to frame time.
// SP supplies the gravity vector, MP supplies the fixed Z acceleration.
template<class T> constexpr T GravityDelta( const T &velocity, const T &acceleration, float seconds ) {
	return velocity + acceleration * seconds;
}
}
