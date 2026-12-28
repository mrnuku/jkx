// Copyright (C) 2026 JKX
#pragma once

#include "../../weapon/ArsenalPickupPolicy.h"

namespace jkx {
// Pickup_Weapon ignores the map count on a placed gun. A dropped gun can
// give ownership with no ammo. Loose ammunition honors a later script count.
constexpr int PickupQuantitySP( bool ammoOnly, bool dropped, int quantity, int count ) {
	return ammoOnly ? ( count ? count : quantity ) : ( dropped ? count : ( quantity ? quantity : 50 ) );
}

// Raven adds signed counts. Q4 reserves negative ammo for infinite fire,
// so a reduction can empty a reserve but must never grant infinite ammo.
constexpr int AmmoPickupDeltaSP( int reserve, int maximum, int requested ) {
	return requested < -reserve ? -reserve : requested > maximum - reserve ? maximum - reserve : requested;
}

constexpr int AmmoAfterPickupSP( int reserve, int maximum, int requested, bool newWeapon ) {
	if ( reserve < 0 || maximum < 0 || ( reserve >= maximum && !newWeapon ) ) {
		return -1;
	}
	return reserve + AmmoPickupDeltaSP( reserve, maximum, requested );
}
}

inline bool PlanArsenalPickup( const arsenalPickupPolicy_t &policy, bool ammoOnly, int sourceCount, bool owned,
							   int current, int &amount, bool dropped = false, int quantity = -1,
							   int *request = nullptr ) {
	amount = 0;
	if ( sourceCount < -1000000 || sourceCount > 1000000 || current < 0 || current > policy.maximum ||
		 ( ammoOnly && ( policy.slot < 8 || policy.slot > 11 ) ) ) {
		return false;
	}
	// BG_CanItemBeGrabbed grants a missing deployable even with a full reserve.
	// Loose rockets supply ammunition only.
	const bool newWeapon = !owned && ( !ammoOnly || policy.slot != 8 );
	if ( quantity < 0 ) {
		quantity = ammoOnly ? ( policy.slot == 9 ? 4 : 3 ) : 50;
	}
	const int requested = jkx::PickupQuantitySP( ammoOnly, dropped, quantity, sourceCount );
	if ( request ) {
		*request = requested;
	}
	const int after = jkx::AmmoAfterPickupSP( current, policy.maximum, requested, newWeapon );
	if ( after < 0 ) {
		return false;
	}
	amount = after - current;
	return true;
}

inline bool ArsenalPickupExcluded( int flags, int sdkSkill ) {
	const int skill = sdkSkill < 0 ? 0 : ( sdkSkill > 2 ? 2 : sdkSkill );
	return ( flags & ( 1 << ( 8 + skill ) ) ) != 0;
}
