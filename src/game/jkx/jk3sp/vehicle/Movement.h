#pragma once

namespace jkx {
// ProcessMoveCommands uses increments per 60 Hz reference frame in all three families.
constexpr float VehicleSpeedJK3( float speed, int forward, float speedInc, float speedIdleDec, float speedIdle,
								 float speedMin, float speedMax ) {
	if ( forward > 0 && speedInc > 0.0f ) {
		speed += speedInc;
	} else if ( forward < 0 ) {
		if ( speed > speedIdle ) {
			speed -= speedInc;
		} else if ( speed > speedMin ) {
			speed -= speedIdleDec;
		}
	} else if ( speed > 0.0f ) {
		speed = speed > speedIdleDec ? speed - speedIdleDec : 0.0f;
	} else if ( speed < 0.0f ) {
		speed = speed < -speedIdleDec ? speed + speedIdleDec : 0.0f;
	}
	return speed > speedMax ? speedMax : speed < speedMin ? speedMin : speed;
}

constexpr bool VehicleTurboReadyJK3( int now, int turboTime, int recharge, int duration, float turboSpeed ) {
	return turboSpeed > 0.0f && duration > 0 && now - turboTime > recharge;
}
} // namespace jkx
