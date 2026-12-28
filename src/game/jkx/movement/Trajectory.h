// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// BG_EvaluateTrajectoryDelta samples the requested contact time, which
// can precede the current origin after a push. Do not clamp to frame time.
// SP supplies the gravity vector, MP supplies the fixed Z acceleration.
template<class T> constexpr T GravityDelta( const T &velocity, const T &acceleration, float seconds ) {
	return velocity + acceleration * seconds;
}

// G_MissileImpact needs a direction even when stepping on a stationary
// grenade. Both campaigns use the same upward fallback for flechette FX.
template<class Vector> constexpr Vector MissileHeadingSource( const Vector &velocity ) {
	return velocity.LengthSqr( ) == 0.0f ? Vector{ 0.0f, 0.0f, 1.0f } : velocity;
}

// EvaluateTrajectory samples the whole flight segment with the current
// gravity. At a gravity change the new sweep starts at the old position,
// so apply this correction to the destination, never to the trace origin.
template<class T> constexpr T GravityOffset( const T &gravityChange, float seconds ) {
	return gravityChange * ( 0.5f * seconds * seconds );
}

// G_BounceMissile restarts gravity ten milliseconds before hitTime to
// separate the projectile from the impact plane. The hit time is truncated
// before subtracting it from the frame, even after an earlier rebound.
constexpr int BounceLeadSP( int frame, float fraction ) {
	return frame - static_cast<int>( frame * fraction ) + 10;
}
}
