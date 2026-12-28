// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr float RocketSpotlightRadius( float distance ) {
	return distance < 128.0f ? 128.0f : distance > 1024.0f ? 1024.0f : distance;
}

// Academy compares squared distances with a 16-squared allowance. Adding
// sixteen units to the beam length would illuminate much more of the patrol.
constexpr bool InSpotlight( float distanceSquared, float length, float yaw, float pitch, float horizontal,
							float vertical ) {
	return yaw <= horizontal && pitch <= vertical && distanceSquared - 256.0f <= length * length;
}

constexpr bool SpotlightSuspect( float yaw, float pitch, float vertical, float distanceSquared, float nearest ) {
	return yaw <= 90.0f && pitch <= 3.0f * vertical && distanceSquared < nearest;
}
}
