// Copyright (C) 2026 JKX
#ifndef __JKX_JK3SP_VEHICLE_DAMAGE_H__
#define __JKX_JK3SP_VEHICLE_DAMAGE_H__

namespace jkx {

// player_die sends a fast bike out of control. A slower one accelerates
// to full speed only on a shallow slope, otherwise it dies in place.
constexpr float PilotDeathSpeedJK3SP( float speed, float maximum, float vertical ) {
	if ( speed <= maximum * 0.5f ) {
		return -1.0f;
	}
	if ( speed < maximum * 0.9f ) {
		return vertical > -0.3f && vertical < 0.3f ? maximum * 1.25f : 0.0f;
	}
	return speed * 1.25f;
}

} // namespace jkx

#endif
