#pragma once
#include "../weapon/SaberMoveData.h"

namespace jkx {
// BG_SaberInSpecial is a move test, independent of the current animation.
constexpr bool SaberInSpecialJK3MP( saberMoveName_t move ) {
	return ( move >= LS_A_BACKSTAB && move <= LS_A_FLIP_SLASH ) ||
		   ( move >= LS_JUMPATTACK_CART_LEFT && move <= LS_HILT_BASH );
}

constexpr int ForceRegenIntervalJK3MP( int base, bool lone, int wins, int limit ) {
	const int interval = lone ? int( base * ( limit > 0 ? 0.6 + 0.3 * wins / limit : 0.7 ) ) : base;
	return interval > 0 ? interval : 1;
}

// Academy advances the existing deadline, including while at capacity.
// Batch missed pulses when replay resumes on a later command.
constexpr int RegenerateForceJK3MP( int now, int interval, bool blocked, bool boon, int &deadline, int &energy ) {
	if ( blocked ) {
		deadline = now;
		return 0;
	}
	if ( now <= deadline ) {
		return 0;
	}
	const int due = 1 + ( now - deadline - 1 ) / interval;
	deadline += due * interval;
	const int amount = ( due < 100 ? due : 100 ) * ( boon ? 6 : 1 );
	const int gained = amount < 100 - energy ? amount : 100 - energy;
	energy += gained;
	return gained;
}
}
