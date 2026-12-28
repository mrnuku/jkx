// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// SP G_Damage starts the destruction delay as soon as the hull gives out.
// Only then does the full hit reach STAT_HEALTH, which controls the spiral.
constexpr int FighterHealthJK3SP( int actorHealth, int hull, int take ) {
	if ( take <= 0 || take < hull ) {
		return actorHealth;
	}
	return take >= actorHealth ? 0 : actorHealth - take;
}

// Raven's AngleNormalize180 truncates through a 16-bit turn each step.
constexpr float FighterNormalizeJK3( float angle ) {
	const int turn = static_cast<int>( angle * ( 65536.0 / 360.0 ) ) & 65535;
	return ( turn > 32768 ? turn - 65536 : turn ) * ( 360.0f / 65536.0f );
}

// FighterDamageRoutine varies intact death spirals by entity number, even
// in space. Check thirds before parity so every sixth fighter pitches down.
constexpr void FighterDeathJK3( int number, float modifier, bool unrestrained, float &pitch, float &yaw, float &roll ) {
	if ( number % 3 == 0 ) {
		pitch += modifier;
		if ( !unrestrained && pitch > 60.0f ) {
			pitch = 60.0f;
		}
	} else if ( number % 2 == 0 ) {
		pitch -= modifier;
		// Both releases use > here. Snap up to -60, then keep pitching.
		if ( !unrestrained && pitch > -60.0f ) {
			pitch = -60.0f;
		}
	}
	const float step = number % 2 ? modifier : -modifier;
	yaw += step;
	roll += step * 4.0f;
	roll = FighterNormalizeJK3( roll );
}

} // namespace jkx
