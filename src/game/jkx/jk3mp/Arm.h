// Copyright (C) 2026 JKX
#pragma once

#include "../combat/HitRegion.h"

namespace jkx {
enum brokenLimbJK3MP_t {
	ARM_INTACT = 0,
	ARM_LEFT   = 1 << 1,
	ARM_RIGHT  = 1 << 2
};

struct armDamageJK3MP_t {
	int left  = 0;
	int right = 0;

	// G_Damage totals the hand and upper arm on each side. The right
	// arm wins if both qualify when the server enables g_armBreakage.
	constexpr int Record( hitLoc_t location, int damage, bool enabled, bool staff ) {
		if ( location == HL_NONE || damage <= 0 ) {
			return ARM_INTACT;
		}
		if ( location == HL_ARM_RT || location == HL_HAND_RT ) {
			right += damage >= 80 - right ? 80 - right : damage;
		} else if ( location == HL_ARM_LT || location == HL_HAND_LT ) {
			left += damage >= 80 - left ? 80 - left : damage;
		}
		if ( !enabled || staff ) {
			return ARM_INTACT;
		}
		return right >= 80 ? ARM_RIGHT : left >= 80 ? ARM_LEFT : ARM_INTACT;
	}
};

struct armInjuryJK3MP_t {
	int life		= 0;
	int brokenLimbs = ARM_INTACT;
	int start		= 0;

	// A reliable event can arrive before the first snapshot of a new
	// life. Keep it dormant until the matching spawn has been observed.
	constexpr bool Receive( int currentLife, int eventLife, int limbs, int time, int sent ) {
		if ( eventLife <= life || eventLife < currentLife || time < 0 || time > sent ||
			 ( limbs != ARM_LEFT && limbs != ARM_RIGHT ) ) {
			return false;
		}
		life		= eventLife;
		brokenLimbs = limbs;
		start		= time;
		return true;
	}

	constexpr int Active( int currentLife, bool alive ) const {
		return alive && life == currentLife ? brokenLimbs : ARM_INTACT;
	}
};
} // namespace jkx
