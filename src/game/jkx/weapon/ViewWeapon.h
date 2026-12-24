#pragma once

namespace jkx {
struct weaponMotion_t {
	float pitch;
	float yaw;
	float roll;
	float height;
};

// CG_CalculateWeaponPosition. Invert yaw and roll on the other foot,
// but keep the pitch pulse on both steps. Stair drop was disabled in
// Raven's builds, so the view already owns that correction.
constexpr weaponMotion_t CalculateWeaponMotion( bool arena, bool odd, float speed, float bob, float wave, int elapsed,
												float change ) {
	const float scale = odd ? -speed : speed;
	const float gain  = arena ? 0.005f : 0.0075f;
	const float drift = ( arena ? speed + 40.0f : 40.0f ) * wave * 0.01f;
	const float land  = elapsed < 0 || elapsed >= 450 ? 0.0f
						: elapsed < 150				  ? elapsed / 150.0f
													  : ( 450 - elapsed ) / 300.0f;
	return { speed * bob * gain + ( arena ? drift : 0.5f * drift ), scale * bob * 0.01f + drift,
			 scale * bob * gain + drift, change * 0.25f * land };
}

constexpr float WeaponFovOffset( bool arena, float fov ) {
	const float base = arena ? 90.0f : 80.0f;
	return fov > base ? ( arena ? -0.2f : -0.1f ) * ( fov - base ) : 0.0f;
}

// CG_AddViewWeapon and CG_AddPlayerWeapon use a one-second visual
// ramp even when the weapon finishes charging its damage earlier.
constexpr float ChargeShake( bool arena, int elapsed ) {
	const float val = elapsed * 0.001f;
	return elapsed < 0 ? 0.0f : elapsed > 1000 ? ( arena ? 0.2f : 0.1f ) : val * val * ( arena ? 0.6f : 0.3f );
}

constexpr float ChargeDiameter( float progress, float random, bool demp ) {
	return 6.0f * ( progress + 0.5f * random ) * ( demp ? 1.75f : 1.0f );
}
}
