// Copyright (C) 2026 JKX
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

// CG_RagDoll tests broadsword before EF_RAG. The flag bypasses the
// speed and contact tests only once the client permits ragdolls.
constexpr bool StartFallerFigure( int broadsword, bool attempted ) {
	return broadsword != 0 && !attempted;
}

// faller_think publishes ExPhys velocity times ten as trDelta.
// CG_RagDoll doubles trDelta in flight and clears it on any support.
constexpr float FallerFigureVelocityScale( bool grounded ) {
	return grounded ? 0.0f : 20.0f;
}
} // namespace jkx
