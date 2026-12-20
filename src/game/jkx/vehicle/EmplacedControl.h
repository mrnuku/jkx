#pragma once

namespace jkx {
constexpr float EWebExitRadius( float minimum, float driverWidth, float gunWidth ) {
	const float maximum = ( driverWidth + gunWidth ) * 0.75f;
	return minimum >= maximum - 1.0f ? minimum + 8.0f : maximum;
}

constexpr bool ExitEmplacedWeapon( bool academy, bool ready, bool use, int forward, int up ) {
	return ready && ( use || forward < 0 || ( academy && up > 0 ) );
}

constexpr bool EmplacedAbsorbsDamage( bool eweb, bool vulnerable ) {
	return !eweb && vulnerable;
}
}
