// Copyright (C) 2026 JKX
#pragma once

#include "../../GameVariant.h"

namespace jkx {
constexpr int airSupply = 12000;

struct exposure_t {
	int	 waterlevel;
	bool mouthWet;
	bool lava;
	bool slime;
	bool noclip;
	bool airTank;
	bool envirosuit;
};

struct worldDamage_t {
	int	 airOutTime;
	int	 damage;
	int	 drown;
	int	 lava;
	int	 slime;
	bool suitEvent;
};

// P_WorldEffects runs on living clients. SP tests the mouth even when the
// hull and view disagree. MP relies on the shared movement water level.
constexpr worldDamage_t WorldEffects( gameVariant_t variant, int now, int airOutTime, int damage, int painDebounce,
									  exposure_t exposure ) {
	const bool	  multiplayer = variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP;
	worldDamage_t result	  = { airOutTime, damage, 0, 0, 0, false };
	if ( exposure.noclip ) {
		result.airOutTime = now + airSupply;
		return result;
	}
	if ( multiplayer ? exposure.waterlevel != 3 : !exposure.mouthWet || exposure.airTank ) {
		result.airOutTime = now + airSupply;
		result.damage	  = 2;
	} else if ( multiplayer && exposure.envirosuit ) {
		result.airOutTime = now + 10000;
	} else if ( airOutTime < now ) {
		// Advance from the old deadline so slow frames don't postpone ticks.
		result.airOutTime += 1000;
		result.damage = damage >= 13 ? 15 : damage + 2;
		result.drown  = result.damage;
		// The gurp replaces ordinary pain before the sizzle check.
		painDebounce = now + 200;
	}
	if ( exposure.waterlevel && ( exposure.lava || exposure.slime ) &&
		 ( multiplayer ? painDebounce <= now : painDebounce < now ) ) {
		if ( multiplayer && exposure.envirosuit ) {
			result.suitEvent = true;
		} else {
			if ( exposure.lava ) {
				result.lava = ( multiplayer ? 30 : 15 ) * exposure.waterlevel;
			}
			if ( exposure.slime ) {
				result.slime = multiplayer ? 10 * exposure.waterlevel : 1;
			}
		}
	}
	return result;
}
} // namespace jkx
