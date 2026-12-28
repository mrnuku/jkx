// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr bool ActionSampleJK3MP( int now, int sampled ) {
	return sampled >= 0 && sampled <= now && now - sampled <= 300;
}

constexpr float ActionBlendJK3MP( float distanceSquared, float scale ) {
	// CG_ThirdPersonActionCam holds the last point within 64 units.
	return distanceSquared > 64.0f * 64.0f ? 0.1f * scale : 0.0f;
}
}
