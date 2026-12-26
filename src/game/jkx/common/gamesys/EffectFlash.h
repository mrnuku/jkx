#pragma once

namespace jkx {
// CFlash::Init samples the view once. A nearby burst can still light
// the view from behind, beyond 100 units it must be in the forward cone.
constexpr float FlashScale( float distance, float facing ) {
	if ( distance > 600.0f || ( facing < 0.5f && distance > 100.0f ) ) {
		return 0.0f;
	}
	return ( facing < 0.5f ? facing + 1.1f : facing ) * ( 1.0f - distance * distance / ( 600.0f * 600.0f ) );
}

// demp2/altDetonate combines linear and nonlinear RGB, then modulates
// their average once per simulation frame, independently of gameplay RNG.
constexpr float PulseFlashWeight( int age, float draw ) {
	const float linear	= 1.0f - age / 120.0f;
	const float delayed = age > 60 ? 1.0f - ( age - 60 ) / 60.0f : 1.0f;
	return ( linear + delayed ) * 0.5f * draw;
}

// Scheduler culls before sampling count 0..1. The walker omits
// the second wave's tighter range.
constexpr bool FlashEcho( bool walker, float distanceSquared, float draw ) {
	return ( walker || distanceSquared <= 400 * 400 ) && draw >= 0.5f;
}
}
