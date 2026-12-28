// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// P_DamageFeedback encodes in 256 steps. CG_DamageFeedback decodes
// against 255 instead. The campaign playerState transmits signed pitch,
// Outcast MP wraps the byte and Academy MP clamps before transmission.
constexpr int DamageAngle( float degrees, bool arena, bool academy ) {
	const int encoded = int( degrees * ( 256.0 / 360.0 ) );
	if ( arena && academy && encoded < 0 ) {
		return 0;
	}
	const int bits = encoded & 255;
	return !arena && bits >= 128 && degrees < 0 ? bits - 256 : bits;
}

constexpr float DamageDegrees( int angle ) {
	return float( angle / 255.0 * 360.0 );
}

constexpr float DamageCoordinate( float delta, float depth ) {
	const float offset = delta / ( depth > 0.1f ? depth : 0.1f );
	return offset < -1 ? -1 : offset > 1 ? 1 : offset;
}

constexpr float DamageBlobFade( int elapsed ) {
	return elapsed <= 0 || elapsed >= 500 ? 0.0f : 1.0f - elapsed / 500.0f;
}

constexpr int DamageBlobChannel( int type, int channel ) {
	return ( channel == 0 && type != 1 ) || ( channel == 1 && type != 0 ) ? 180 : 50;
}

constexpr bool DamageEventSP( int now, int debounce, int blood, bool godmode, bool walker ) {
	return blood > 0 && now > debounce && !godmode && !walker;
}

// CG_DamageFeedback makes the same blow more pronounced as health falls.
constexpr float DamageKick( int health, int damage ) {
	const float scaled = damage * ( health < 40 ? 1.f : 40.f / health );
	return scaled < 5 ? 5 : scaled > 10 ? 10 : scaled;
}

constexpr float DamageDeflection( int elapsed ) {
	if ( elapsed < 0 || elapsed >= 500 ) {
		return 0;
	}
	return elapsed < 100 ? elapsed / 100.f : ( 500 - elapsed ) / 400.f;
}
}
