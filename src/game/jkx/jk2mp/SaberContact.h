#pragma once
#include "../weapon/SaberMoveData.h"

namespace jkx {
// WP_SabersCheckLock tests each attack direction on both actors in order.
// A recognized cut against the wrong quadrant stops the search.
inline saberMoveName_t DuelLockLead( saberMoveName_t a, saberMoveName_t b ) {
	const saberMoveName_t cuts[] = { LS_A_T2B, LS_A_TR2BL, LS_A_TL2BR, LS_A_L2R, LS_A_R2L };
	for ( saberMoveName_t cut : cuts ) {
		if ( a == cut || b == cut ) {
			return cut;
		}
	}
	return LS_NONE;
}

inline bool DuelLockOpponent( saberMoveName_t lead, saberMoveName_t other, bool wide ) {
	if ( wide || lead == LS_A_T2B ) {
		return true;
	}
	switch ( lead ) {
		case LS_A_TR2BL:
			return other == lead || other == LS_A_BR2TL || other == LS_PARRY_UL || other == LS_PARRY_LR;
		case LS_A_TL2BR:
			return other == lead || other == LS_A_BL2TR || other == LS_PARRY_UR || other == LS_PARRY_LL;
		case LS_A_L2R:
			return other == LS_A_TL2BR || other == LS_PARRY_UR || other == LS_PARRY_LR;
		case LS_A_R2L:
			return other == LS_A_TR2BL || other == LS_PARRY_UL || other == LS_PARRY_LL;
		default:
			return false;
	}
}

// ClientThink_real accumulates three rising edges per PM_SaberLocked advance.
inline int SaberLockPressure( bool attack, bool &pressed, int &hits, int offense ) {
	const bool tap = attack && !pressed;
	pressed		   = attack;
	if ( tap ) {
		++hits;
	}
	if ( hits < 3 ) {
		return -1;
	}
	hits -= 3;
	return offense + 1;
}

constexpr bool SaberLockDistance( float distanceSquared ) {
	return distanceSquared >= 64 && distanceSquared <= 6400;
}

// Raven JK2MP WP_SabersCheckLock. A normal free-for-all has no paired contests.
constexpr bool SaberLockMode( bool tournament, bool mutualDuel ) {
	return tournament || mutualDuel;
}

// The SP broken-guard and knockaway finishers drop a loose hilt.
// JK2MP keeps the saber equipped, even on a broken parry.
constexpr bool CanDropHeldSaber( bool multiplayer ) {
	return !multiplayer;
}
}
