// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {
// Outcast MP computes blast attenuation, but neither CG_ExplosionEffects nor
// SFxHelper::CameraShake actually submits the result to the camera.
constexpr bool ExplosionShake( gameVariant_t variant ) {
	return variant == gameVariant_t::JK2SP || variant == gameVariant_t::JK3SP || variant == gameVariant_t::JK3MP;
}

constexpr float ShakeAmplitude( float amplitude ) {
	return amplitude > 16.0f ? 16.0f : amplitude;
}

constexpr float ShakeStrength( float amplitude, int elapsed, int duration, float fov ) {
	if ( duration <= 0 || elapsed < 0 || elapsed > duration ) {
		return 0.0f;
	}
	// Raven applies the FOV factor to elapsed time, not the initial amplitude.
	return amplitude * ( 1.0f - ( float( elapsed ) / duration ) * ( fov / 90.0f ) );
}
}
