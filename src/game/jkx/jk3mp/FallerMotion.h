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

// CG_General smooths EF_CLIENTSMOOTH objects only against world support
// or in flight. A platform already has its own moving reference frame.
constexpr float GeneralModelBlendJK3MP( bool onEntity, float distanceSquared, float timeScale ) {
	return SmoothFaller( onEntity, distanceSquared ) ? 0.5f * timeScale : 1.0f;
}
} // namespace jkx
