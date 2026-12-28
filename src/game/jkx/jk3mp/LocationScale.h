// Copyright (C) 2026 JKX
#pragma once

#include "../combat/HitRegion.h"

namespace jkx {
// G_LocationBasedDamageModifier truncates before the later damage floor.
// Idle blade contact must not gain or lose damage according to the limb.
constexpr int LocationBasedDamageModifierJK3MP( int damage, hitLoc_t region, bool saber, bool noHitLoc ) {
	if ( noHitLoc || ( saber && damage <= 1 ) ) {
		return damage;
	}
	switch ( region ) {
		case HL_FOOT_RT:
		case HL_FOOT_LT:
			return static_cast<int>( damage * 0.5 );
		case HL_LEG_RT:
		case HL_LEG_LT:
			return static_cast<int>( damage * 0.7 );
		case HL_ARM_RT:
		case HL_ARM_LT:
			return static_cast<int>( damage * 0.85 );
		case HL_HAND_RT:
		case HL_HAND_LT:
			return static_cast<int>( damage * 0.6 );
		case HL_HEAD:
			return static_cast<int>( damage * 1.3 );
		default:
			return damage;
	}
}
}
