// Copyright (C) 2026 JKX
#pragma once
#include "../../GameVariant.h"

namespace jkx {
constexpr int saberAltAttackPowerFB = 25;

// PM_WeaponLightsaber permits the last quarter second of BOTH_ROLL_F only.
// The original SP controls do not charge for non-kata special moves.
constexpr int RollStabCost( gameVariant_t variant, bool newControls, bool forward, int remaining, bool attack,
							bool inFlight, bool restricted, int power ) {
	if ( ( variant != gameVariant_t::JK3MP && variant != gameVariant_t::JK3SP ) || !forward || remaining <= 0 ||
		 remaining > 250 || !attack || restricted || ( variant == gameVariant_t::JK3MP && inFlight ) ) {
		return -1;
	}
	const int cost = variant == gameVariant_t::JK3MP || newControls ? saberAltAttackPowerFB : 0;
	return power >= cost ? cost : -1;
}
} // namespace jkx
