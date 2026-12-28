// Copyright (C) 2026 JKX
#pragma once
#include "../mp/ForceRegen.h"
#include "../weapon/SaberMoveData.h"

namespace jkx {
// Academy borrows FP_PULL's unused debounce for the sustained cost.
// The debit precedes DoGripAction and stops the hold on the last point.
constexpr bool DrainGripJK3MP( int now, int &deadline, int &energy ) {
	if ( deadline < now ) {
		deadline = now + 100;
		if ( energy > 0 ) {
			--energy;
		}
	}
	return energy > 0;
}

// BG_SaberInSpecial is a move test, independent of the current animation.
constexpr bool SaberInSpecialJK3MP( saberMoveName_t move ) {
	return ( move >= LS_A_BACKSTAB && move <= LS_A_FLIP_SLASH ) ||
		   ( move >= LS_JUMPATTACK_CART_LEFT && move <= LS_HILT_BASH );
}

constexpr int ForceRegenIntervalJK3MP( int base, bool lone, int wins, int limit, bool fastClass = false,
									   bool forceLimited = false ) {
	// A restrictive Siege objective overrides even CFL_FASTFORCEREGEN.
	if ( forceLimited ) {
		return 7000;
	}
	const int interval = fastClass ? base / 5
						 : lone	   ? int( base * ( limit > 0 ? 0.6 + 0.3 * wins / limit : 0.7 ) )
								   : base;
	return interval > 0 ? interval : 1;
}

// Academy advances the existing deadline, including while at capacity.
// Batch missed pulses when replay resumes on a later command.
constexpr int RegenerateForceJK3MP( int now, int interval, bool blocked, bool boon, int &deadline, int &energy,
									int pulse = 1 ) {
	if ( blocked ) {
		deadline = now;
		return 0;
	}
	if ( now <= deadline ) {
		return 0;
	}
	const int due = 1 + ( now - deadline - 1 ) / interval;
	deadline += due * interval;
	return ForcePowerRegenerate( due, boon, energy, pulse );
}
}
