// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// CGCam_Pan wraps the tied half-turn, unless the script explicitly picks a direction.
constexpr float CameraPanDelta( float direct, float direction ) {
	if ( direct == 0.0f ) {
		return 0.0f;
	}
	const float wrapped = direct < 0.0f ? direct + 360.0f : direct - 360.0f;
	if ( direction == 0.0f ) {
		return direct > -180.0f && direct < 180.0f ? direct : wrapped;
	}
	return ( direction < 0.0f ) == ( direct < 0.0f ) ? direct : wrapped;
}

constexpr float CameraFollowFraction( int elapsed, float speed, bool snap ) {
	return snap ? 1.0f : elapsed * speed * 0.0001f;
}

constexpr float CameraCornerSpeed( float speed, float initial, float authored, float radius ) {
	if ( authored > 0.0f ) {
		return authored * 0.1f;
	}
	return authored < 0.0f || radius < 0.0f ? initial : speed;
}

constexpr float CameraDistanceSpeed( float speed, float error, float dot, int elapsed ) {
	const float target = dot > 0.0f ? error : dot < 0.0f ? -error : 0.0f;
	const float limit  = elapsed * 0.1f;
	if ( target > speed + limit ) {
		return speed + limit;
	}
	return target < speed - limit ? speed - limit : target;
}

// Both campaign views blend positions for five seconds on the leading
// edge of Force Speed, returning to the exact eye point over the last 100 ms.
constexpr float SpeedCameraFactor( int elapsed ) {
	return elapsed < 0 || elapsed >= 5000 ? 1.0f : elapsed <= 4900 ? 0.75f : 0.75f + ( elapsed - 4900 ) * 0.0025f;
}
} // namespace jkx
