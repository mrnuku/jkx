// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr bool BurnExpired( bool multiplayer, int elapsed ) {
	return multiplayer ? elapsed > 1500 : elapsed >= 2000;
}

constexpr bool ReplayBurnMP( int elapsed, bool hidden, int life, int contactLife ) {
	return !hidden && elapsed >= 0 && !BurnExpired( true, elapsed ) && life > 0 && life == contactLife;
}

// RB_CalcDisintegrateColors compares in squared model units. Its bands
// therefore get narrower as the radius grows away from the contact.
constexpr float BurnDistance( int elapsed, float distanceSquared ) {
	const float radius = elapsed * 0.045f;
	return distanceSquared - radius * radius;
}

constexpr int BurnIntensity( float distance ) {
	return distance < 0 ? -1 : distance < 60 ? 0 : distance < 150 ? 0x6f : distance < 180 ? 0xaf : 255;
}

// The original renderer tests interpolated alpha >= 0.75. Encode an
// intersection as 3 + the edge's starting corner, keeping face winding.
inline constexpr float burnAlpha = 0.75f;

struct burnFace_t {
	int count;
	int corners[ 4 ];
};

constexpr burnFace_t BurnFace( int visible ) {
	burnFace_t result = { };
	for ( int i = 0; i < 3; ++i ) {
		const bool current = ( visible & ( 1 << i ) ) != 0;
		const bool next	   = ( visible & ( 1 << ( ( i + 1 ) % 3 ) ) ) != 0;
		if ( current ) {
			result.corners[ result.count++ ] = i;
		}
		if ( current != next ) {
			result.corners[ result.count++ ] = i + 3;
		}
	}
	return result;
}

constexpr bool BurnShell( bool multiplayer, bool academy ) {
	// Outcast MP disabled the second pass because it sorted inconsistently.
	return !multiplayer || academy;
}
} // namespace jkx
