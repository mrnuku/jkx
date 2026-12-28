// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr float SpeederSwimLimitJK3( float wish, float speed ) {
	return wish > speed * 0.5f ? speed * 0.5f : wish;
}

// Both Academy PM_Friction paths keep water drag during knockback.
// Only the campaign replaces the profile coefficient in free fall.
constexpr float SpeederFrictionJK3( bool arena, bool flying, float length, float profile, float seconds, int waterLevel,
									bool knockback ) {
	if ( length < 1 ) {
		return 0;
	}
	const float friction = !arena && flying ? 0.1f : profile;
	const float drop =
		( knockback ? 0.0f : ( length < 100 ? 100 : length ) * friction * seconds ) + length * waterLevel * seconds;
	return drop >= length ? 0.0f : ( length - drop ) / length;
}

constexpr float WaterLiftJK3( float buoyancy, float height, float hover, float depth ) {
	const float target = buoyancy * ( height * 0.5f ) - hover * 0.5f;
	return buoyancy > 0 && depth > target ? depth - target : 0.0f;
}

constexpr float HoverLiftJK3( bool arena, float fraction ) {
	if ( arena ) {
		return fraction > 0.5f ? 1.0f - fraction : ( 0.5f - fraction * fraction ) * 2.0f;
	}
	return 0.3f - fraction;
}

// PM_Accelerate lets a vehicle edict in MP actively shed excess speed.
// SP only adds velocity and boosts the request when reversing direction.
constexpr float HoverAccelerationJK3( bool arena, float current, float wish, float traction, float seconds ) {
	if ( !arena && current < 0.0f ) {
		wish *= 1.35f;
	}
	const float remaining = wish - current;
	const float step	  = traction * seconds * wish;
	if ( remaining < 0.0f ) {
		return !arena ? 0.0f : remaining < -step ? -step : remaining;
	}
	return remaining > step ? step : remaining;
}
} // namespace jkx
