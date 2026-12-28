// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// CG_AddSaberBlade: campaign trails are started explicitly. MP uses
// move data or the locally observed speed, super break and flight state.
constexpr int SaberTrailLife( bool academy, bool arena, int duration, int style, bool speed, bool superBreak,
							  bool flying ) {
	if ( style > 1 || ( duration <= 0 && !speed && !superBreak && !flying ) ) {
		return 0;
	}
	if ( !academy ) {
		return 40;
	}
	if ( arena ) {
		const int normal = duration > 0 ? duration / 5 : superBreak ? 150 : 40;
		return style == 1 ? normal * 2 : normal;
	}
	const int active = flying ? 150 : superBreak ? 200 : duration;
	return active / ( style == 1 ? 2 : 5 );
}

constexpr bool SaberTrailStale( bool arena, int elapsed ) {
	return elapsed < 0 || ( arena ? elapsed >= 2000 : elapsed > 80 );
}

constexpr bool SaberTrailSampleDue( bool academyArena, int elapsed, int trailMode ) {
	return elapsed > 2 || ( academyArena && trailMode == 2 && elapsed > 0 );
}

// Only Academy MP drops distant flashes instead of clamping the range.
constexpr float SaberClashSize( bool academyMP, int age, float distance ) {
	if ( age < 0 || age >= 100 || ( academyMP && distance > 1200.0f ) ) {
		return 0.0f;
	}
	const float range = !academyMP && distance > 800.0f ? 800.0f : distance;
	const float scale = ( 100 - age ) / 150.0f * ( 2.35f - range / 400.0f );
	return 600.0f * ( academyMP && scale < 0.001f ? 0.001f : scale );
}
} // namespace jkx
