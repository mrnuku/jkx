// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr float MissileDamping( bool pellet, bool bow, bool multiplayer ) {
	return pellet ? 0.25f : bow ? 1.0f : multiplayer ? 0.65f : 0.5f;
}

constexpr bool MissileStops( bool pellet, bool bow, bool multiplayer, float normalZ, float reboundZ,
							 float speedSquared ) {
	// Raven checks the vertical component on fairly level ground for
	// shrapnel. Arena grenades must lose their sideways speed as well.
	return !bow &&
		   ( pellet || !multiplayer ? normalZ > 0.7f && reboundZ < 40.0f : normalZ > 0.2f && speedSquared < 1600.0f );
}

constexpr int ShrapnelBounces( bool multiplayer, int draw ) {
	// SP clears EF_BOUNCE_SHRAPNEL only *below* zero. Include the
	// final contact in the native positive count, reserving -1 for unlimited.
	return multiplayer ? 5 + draw : 2 + draw;
}
} // namespace jkx
