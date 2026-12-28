// Copyright (C) 2026 JKX
#pragma once

#include "ForceLoadout.h"

namespace jkx {

// CG_Player displays the first three bits in power order, even when
// g_maxHolocronCarry is unlimited. Acquisition order controls drops only.
constexpr int OrbitPowerMP( int mask, int slot ) {
	if ( slot < 0 || slot >= 3 ) {
		return -1;
	}
	for ( int power = 0; power < forceLoadout_t::Count; ++power ) {
		if ( mask & ( 1 << power ) ) {
			if ( slot == 0 ) {
				return power;
			}
			--slot;
		}
	}
	return -1;
}

constexpr int OrbitPhaseMP( int time, int slot ) {
	return ( time / ( slot == 2 ? 6 : 8 ) ) & 255;
}

// Each set bit selects one additive saber layer (red, green, blue).
constexpr int OrbitGlowMP( int power ) {
	return forcePowerSide[ power ] == 2			   ? 1
		   : forcePowerSide[ power ] == 1		   ? 7
		   : power >= forceLoadout_t::SaberOffense ? 2
												   : 6;
}

// CG_General pulses the loose sprite more slowly than CG_Player's
// carried sprite. Neither clock follows the solid shell's tint.
constexpr float HolocronGlowRateMP( bool carried ) {
	return carried ? 0.004f : 0.002f;
}

constexpr float HolocronGlowAlphaMP( int channels, float pulse ) {
	const float alpha = pulse * 12 * ( channels == 1 ? 3.0f : channels == 6 ? 0.5f : 1.5f );
	return alpha > 1.0f ? 1.0f : alpha;
}

} // namespace jkx
