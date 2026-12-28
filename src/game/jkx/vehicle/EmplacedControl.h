// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Both SP clients scale the existing look sensitivity. Academy MP assigns
// a fixed value instead. Outcast MP's 0.2 is for usingATST, not the gun.
constexpr int EmplacedLookPercent( bool multiplayer, bool academy, bool operating, int normal ) {
	if ( !operating || ( multiplayer && !academy ) ) {
		return normal;
	}
	if ( multiplayer ) {
		return 20;
	}
	const int percent = normal > 0 && normal < 100 ? normal : 100;
	return percent < 4 ? 1 : percent / 4;
}

constexpr float EmplacedPitchSP( bool eweb, float pitch ) {
	const float lowest	= eweb ? -15.0f : -35.0f;
	const float highest = eweb ? 10.0f : 30.0f;
	return pitch < lowest ? lowest : pitch > highest ? highest : pitch;
}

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
