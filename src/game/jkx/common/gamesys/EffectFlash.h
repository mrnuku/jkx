// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// AddScheduledEffects hands off a due primitive to FX_AddPrimitive.
// Late movement can catch up, but a flash still gets its full lifetime.
constexpr bool StartScheduledFlash( int now, int &start, int &end ) {
	if ( now < start ) {
		return false;
	}
	end += now - start;
	start = now;
	return true;
}

// CFlash::Init samples the view once. A nearby burst can still light
// the view from behind, beyond 100 units it must be in the forward cone.
constexpr float FlashScale( float distance, float facing, bool academyMP = false ) {
	// Only Academy multiplayer extends CFlash::Init. The scheduler's
	// optional per-primitive cull range is checked separately at spawn.
	const float maxRange = academyMP ? 900.0f : 600.0f;
	if ( distance > maxRange || ( facing < 0.5f && distance > 100.0f ) ) {
		return 0.0f;
	}
	return ( facing < 0.5f ? facing + 1.1f : facing ) * ( 1.0f - distance * distance / ( maxRange * maxRange ) );
}

constexpr bool FlashInRange( bool pulse, bool walker, bool concussion, float distanceSquared ) {
	return pulse || walker || distanceSquared <= ( concussion ? 300 * 300 : 600 * 600 );
}

// Quantize each sprite before additive blending, as in CFlash::Draw.
constexpr float FlashChannel( float value ) {
	return value <= 0.0f ? 0.0f : value >= 1.0f ? 1.0f : int( value * 255.0f ) / 255.0f;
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
