// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// The SP client console can toggle the view directly. Only the server
// inventory commands require an item. A lit thrown saber blocks entry.
constexpr bool ToggleOpticsSP( bool direct, bool held, bool entering, bool thrown ) {
	return ( direct || held ) && !( entering && thrown );
}

constexpr float OpticFraction( float value ) {
	return value < 0.f ? 0.f : value > 1.f ? 1.f : value;
}

constexpr float OpticPulse( float pulse ) {
	const float value = pulse * 0.5f + 0.5f;
	return value * value;
}

constexpr float GoggleLightOffsetSP( float directed, float bladeFraction ) {
	// CG_DrawZoomMask stops the needle at the upper edge when the saber lifts the sample above grid white.
	const float light = ( 128.f - ( directed * 255.f + bladeFraction * 200.f ) ) * .5f;
	return light < -81.f ? -81.f : light;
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
