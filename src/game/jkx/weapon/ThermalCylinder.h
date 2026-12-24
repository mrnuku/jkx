#pragma once

namespace jkx {
// FX_LINEAR plus FX_NONLINEAR is an even blend with a second ramp
// which remains at the initial radius until its own authored breakpoint.
constexpr float ThermalRadius( float start, float end, float percent, float age ) {
	if ( percent <= 0 ) {
		return start + ( end - start ) * age;
	}
	const float phase	= percent / 100.0f;
	const float delayed = age > phase && phase < 1.0f ? ( age - phase ) / ( 1.0f - phase ) : 0.0f;
	return start + ( end - start ) * ( age + delayed ) * 0.5f;
}

constexpr int ThermalSides( bool arena, float distance, float fov ) {
	const int	maximum = arena ? 32 : 40;
	const float detail	= 1.0f - distance * ( fov / 90.0f ) / ( arena ? 1024.0f : 2048.0f );
	const int	sides	= int( maximum * detail );
	return sides < 8 ? 8 : sides > maximum ? maximum : sides;
}
}
