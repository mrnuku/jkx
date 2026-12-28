// Copyright (C) 2026 JKX
#pragma once

class idVec3;

namespace jkx {
void ChasePoint( idVec3 &current, const idVec3 &ideal, float damp, float elapsed );

constexpr float ChaseRangeJK3( float range ) {
	return range == 80.0f ? 90.0f : range;
}

constexpr float FallTiltSP( int length, int remaining, bool recovering ) {
	const int progress = recovering ? remaining : length - remaining;
	if ( length <= 0 || progress <= 0 ) {
		return 0.0f;
	}
	return progress * 2 >= length ? 1.0f : progress * 2.0f / length;
}

// Raven's damping factors describe the fraction covered in 50 milliseconds.
constexpr float ChaseStiffness( float degrees, int elapsed ) {
	if ( elapsed <= 0 || degrees <= elapsed ) {
		return 0.0f;
	}
	return degrees > elapsed * 2.5f ? 0.75f : ( degrees / elapsed - 1.0f ) * 0.5f;
}

constexpr float ChaseDamping( bool academy, float damp, float pitch, float stiff ) {
	if ( damp == 0.0f ) {
		return 0.0f;
	}
	// Looking steeply up or down tightens the camera, less so in Academy.
	const float fraction = pitch / ( academy ? 115.0f : 89.0f );
	const float tilted	 = damp + ( 1.0f - damp ) * ( fraction * fraction );
	return tilted + ( 1.0f - tilted ) * stiff;
}
}
