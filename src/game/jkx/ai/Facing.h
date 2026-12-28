// Copyright (C) 2026 JKX
#pragma once

#include "../weapon/WeaponIdentity.h"

namespace jkx {

constexpr bool FacingExactSP( float yawError, float pitchError ) {
	// Test the incoming errors, not the decayed angles from this command.
	return yawError >= -0.01f && yawError <= 0.01f && pitchError >= -0.01f && pitchError <= 0.01f;
}

// NPC_UpdateAngles uses the same fixed command step on pitch and yaw.
constexpr float FacingStep( float speed, bool emplaced, bool rocketIdle, float scale, bool fastAim ) {
	const float rate = emplaced ? 20.0f : rocketIdle ? 1.0f : speed;
	return ( 60.0f + rate * scale * ( fastAim ? 30.0f : 3.0f ) ) * 0.05f;
}

constexpr bool FastAimJK3SP( weapon_t weapon ) {
	return weapon == weapon_t::WP_BLASTER_PISTOL || weapon == weapon_t::WP_BLASTER ||
		   weapon == weapon_t::WP_BOWCASTER || weapon == weapon_t::WP_REPEATER || weapon == weapon_t::WP_FLECHETTE ||
		   weapon == weapon_t::WP_BRYAR_PISTOL || weapon == weapon_t::WP_NOGHRI_STICK;
}

} // namespace jkx
