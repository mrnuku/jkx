#pragma once

namespace jkx {
// BG_EvaluateTrajectoryDelta samples the requested contact time, which
// can precede the current origin after a push. Do not clamp to frame time.
// SP supplies the gravity vector, MP supplies the fixed Z acceleration.
template<class T> constexpr T GravityDelta( const T &velocity, const T &acceleration, float seconds ) {
	return velocity + acceleration * seconds;
}

// G_BounceMissile restarts gravity ten milliseconds before hitTime to
// separate the projectile from the impact plane. The hit time is truncated
// before subtracting it from the frame, even after an earlier rebound.
constexpr int BounceLeadSP( int frame, float fraction ) {
	return frame - static_cast<int>( frame * fraction ) + 10;
}
}
