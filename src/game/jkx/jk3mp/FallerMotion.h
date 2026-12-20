#pragma once

namespace jkx {
// faller_think tests velocity before G_RunExPhys. faller_touch tests
// the damped incoming velocity, before the normal adds its rebound.
constexpr bool FallerImpact( float velocityZ, int now, int debounce ) {
	return velocityZ < -100.0f && debounce < now;
}

constexpr bool SmoothFaller( bool onEntity, float distanceSquared ) {
	return !onEntity && distanceSquared <= 18000.0f;
}
} // namespace jkx
