// Copyright (C) 2026 JKX
#include "src/game/jkx/common/hud/ViewTint.h"

static constexpr bool TestTintEnvelope( ) {
	jkx::tintEnvelope_t tint;
	if ( tint.Update( 100, true, false ) != 0.0f || tint.Update( 775, true, false ) != 0.075f ||
		 tint.Update( 1450, true, false ) != 0.15f || tint.Update( 1500, true, true ) != 0.0f ||
		 tint.Update( 1600, false, false ) != 0.15f || tint.Update( 2600, false, false ) != 0.15f ) {
		return false;
	}
	const float faded = tint.Update( 3600, false, false );
	return faded > 0.144f && faded < 0.146f && tint.Update( 3600, false, false ) == faded &&
		   tint.Update( 3700, false, true ) == 0.0f && tint.Update( 3800, false, false ) == 0.0f;
}

static constexpr bool TestRageTransition( ) {
	jkx::viewTint_t tint;
	float			red = 0.0f;
	return tint.Rage( 100, false, true, false, red ) == 0.0f && tint.Rage( 200, false, false, true, red ) == 0.15f &&
		   red == 0.6f && tint.Rage( 300, true, false, true, red ) == 0.15f && red == 0.2f &&
		   tint.Rage( 400, true, false, true, red ) == 0.0f && tint.Rage( 500, false, false, true, red ) == 0.15f &&
		   red == 0.2f && tint.Rage( 600, false, false, false, red ) == 0.15f && red == 0.2f;
}

static_assert( TestTintEnvelope( ) );
static_assert( TestRageTransition( ) );
