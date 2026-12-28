// Copyright (C) 2026 JKX
#pragma once
#include "../combat/HitRegion.h"

namespace jkx {

// Preserve Raven's asymmetric table. Both chest sides dodge forward-right.
constexpr int DodgeAnimMP( hitLoc_t hit ) {
	switch ( hit ) {
		case HL_BACK_RT:
		case HL_BACK:
		case HL_CHEST:
		case HL_WAIST:
		case HL_HEAD:
			return 1;
		case HL_CHEST_RT:
		case HL_CHEST_LT:
		case HL_BACK_LT:
			return 2;
		case HL_ARM_RT:
		case HL_HAND_RT:
			return 3;
		case HL_ARM_LT:
		case HL_HAND_LT:
			return 4;
		default:
			return 0;
	}
}

// PM_WeaponLightsaber owns weaponTime through the current move and lock
// recovery. A thrown hilt or an expired move tag alone does not occupy it.
constexpr bool DodgeWeaponBusyMP( int now, int attackUntil, int moveUntil, int lockUntil ) {
	return attackUntil > now || moveUntil > now || lockUntil > now;
}

constexpr bool CanDodgeMP( int mode, bool grounded, bool busy, int sight, bool active, int speed, int energy ) {
	if ( !mode || !grounded || busy ) {
		return false;
	}
	return mode == 2 ? !active && speed > 0 && energy >= 50 : sight == 3;
}

// Academy passes the duration override into WP_ForcePowerAvailable as
// the cost as well, so a normal 100-point reservoir cannot start Speed.
constexpr bool DodgeSpeedMP( bool academy, int now, int &energy, int &until ) {
	if ( energy < ( academy ? 500 : 50 ) ) {
		return false;
	}
	energy -= 12; // (int)(500 * 0.025)
	until = now + 500;
	return true;
}

} // namespace jkx
