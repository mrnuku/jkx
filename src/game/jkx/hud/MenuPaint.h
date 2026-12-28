// Copyright (C) 2026 JKX
#pragma once

#include <math.h>

namespace jkx {
// Item_TextColor divides the integer display clock before taking the
// sine. The resulting step is visible even on high refresh displays.
constexpr int MenuFocusPhase( int milliseconds ) {
	return milliseconds / 75;
}

// LerpColor darkens all four focus channels, including alpha.
inline float MenuFocusPulse( int milliseconds ) {
	const float fraction = float( 0.5 + 0.5 * sin( double( MenuFocusPhase( milliseconds ) ) ) );
	return 1.0f + fraction * ( 0.8f - 1.0f );
}
}
