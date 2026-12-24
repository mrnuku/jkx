#pragma once

namespace jkx {
constexpr float OpticFraction( float value ) {
	return value < 0.f ? 0.f : value > 1.f ? 1.f : value;
}

constexpr float OpticPulse( float pulse ) {
	const float value = pulse * 0.5f + 0.5f;
	return value * value;
}

constexpr float ZoomScale( float fov, bool scope, bool multiplayer ) {
	const float range = scope && multiplayer ? 50.f : 80.f;
	return OpticFraction( ( range - fov ) / range ) * ( scope ? 103.f : 162.f );
}

constexpr float ScopeCharge( int now, int start ) {
	// SP uses ten 150 ms units. MP uses thirty 50 ms units.
	return start < 0 ? 0.f : OpticFraction( ( now - start ) / 1500.f );
}

constexpr bool ShowBearing( int step, float offset ) {
	return step > -10 || offset > 3.f;
}
}
