// Copyright (C) 2026 JKX
#pragma once

class idEventDef;
extern const idEventDef EV_RainThink;

namespace jkx {
struct stormPulse_t {
	bool lit;
	int	 minimum;
	int	 maximum;
};

// fx_rain_think decrements count before testing parity. The final pause
// before the last flash is longer, and completing a burst ignores flashdelay.
constexpr stormPulse_t StormPulse( int remaining ) {
	if ( remaining & 1 ) {
		return { true, 50, 50 };
	}
	if ( !remaining ) {
		return { false, 1000, 12000 };
	}
	return remaining == 2 ? stormPulse_t{ false, 150, 450 } : stormPulse_t{ false, 50, 150 };
}

// Q_irand uses inclusive endpoints with a 15-bit draw, including chance
// rolls where modulo would give small ranges a different distribution.
constexpr int StormRange( int minimum, int maximum, int draw ) {
	return minimum + int( ( static_cast<long long>( draw ) * ( maximum - minimum + 1 ) ) >> 15 );
}
}
