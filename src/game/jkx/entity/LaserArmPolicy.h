// Copyright (C) 2026 JKX
#pragma once

#include "TargetPolicy.h"

namespace jkx {

constexpr float LaserArmStep( float speed ) {
	return speed ? speed * ( TARGET_FRAME_TIME / 1000.0f ) : 3.0f;
}

constexpr float LaserHeadPitch( float pitch ) {
	return pitch < -180.0f ? pitch + 360.0f : pitch > 180.0f ? pitch - 360.0f : pitch;
}

constexpr bool LaserArmTurn( int count, float speed, float &yaw, float &pitch ) {
	// The yaw controls move the arm only. Raven disabled the attachment
	// that would also have rotated the head. Pitch acts directly on it.
	switch ( count ) {
		case 1:
			yaw += speed;
			break;
		case 2:
			yaw -= speed;
			break;
		case 3:
			pitch -= speed;
			if ( pitch < -45.0f ) {
				pitch = -45.0f;
			}
			break;
		case 4:
			pitch += speed;
			if ( pitch > 90.0f ) {
				pitch = 90.0f;
			}
			break;
		default:
			return false;
	}
	return true;
}

constexpr int LaserArmDeadline( int time, float wait ) {
	return wait ? int( time + wait * 1000.0f ) : time + 3000;
}

constexpr int LaserArmDamage( int time, int deadline, int damage ) {
	// attackDebounceTime is inclusive. The terminal tick can still hit.
	return time > deadline ? 0 : damage ? damage : 5;
}

} // namespace jkx
