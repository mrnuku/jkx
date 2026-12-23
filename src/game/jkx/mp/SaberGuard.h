#pragma once

#include "../jk2mp/SaberContact.h"
#include "../jk2mp/SaberThrow.h"
#include "../jk2mp/SaberAttack.h"

namespace jkx {

constexpr bool SaberInBrokenParryMP( bool academy, saberMoveName_t move ) {
	return ( move >= LS_H1_T_ && move <= LS_H1_BL ) || ( academy && move >= LS_V1_BR && move <= LS_V1_B_ );
}

// PM_WeaponLightsaber preserves a broken move already chosen by the clash.
// Both arenas cross the low parries and use a fixed overhead response.
constexpr saberMoveName_t BrokenParryMP( bool academy, saberMoveName_t move ) {
	if ( SaberInBrokenParryMP( academy, move ) ) {
		return move;
	}
	switch ( move ) {
		case LS_PARRY_UP:
			return LS_H1_T_;
		case LS_PARRY_UR:
			return LS_H1_TR;
		case LS_PARRY_UL:
			return LS_H1_TL;
		case LS_PARRY_LR:
			return LS_H1_BL;
		case LS_PARRY_LL:
			return LS_H1_BR;
		case LS_READY:
			return LS_H1_B_;
		default:
			return LS_NONE;
	}
}

constexpr bool SaberGuardPoseMP( bool academy, saberMoveName_t move, bool blocking, int style ) {
	if ( move == LS_READY ) {
		return true;
	}
	// PM_InSaberAnim ends at BOTH_H1_S1_BR. The K6/K7 knockaways
	// come after that range and retain the blocking flag of the move.
	const bool pairedKnockaway = academy && ( style == 6 || style == 7 ) && move >= LS_K1_T_ && move <= LS_K1_BL;
	return blocking && !SaberInBrokenParryMP( academy, move ) &&
		   ( move == LS_NONE || pairedKnockaway || ( move >= LS_PARRY_UP && move <= LS_REFLECT_LL ) );
}

constexpr bool SaberDisarmMP( bool flying, bool paired, bool disarmable, int lockUntil, int now,
							  bool duelLoss = false ) {
	return !flying && !paired && disarmable && ( duelLoss || lockUntil <= now - 100 );
}

constexpr saberMoveName_t ParryCounterMP( bool academy, saberQuadrant_t end ) {
	switch ( end ) {
		case SABER_T:
			return LS_A_T2B;
		case SABER_TR:
			return academy ? LS_A_TR2BL : LS_A_TL2BR;
		case SABER_TL:
			return academy ? LS_A_TL2BR : LS_A_TR2BL;
		case SABER_BR:
			return LS_A_BR2TL;
		case SABER_BL:
			return LS_A_BL2TR;
		default:
			return LS_NONE;
	}
}

constexpr bool StartBounceMP( bool academy, saberMoveName_t move ) {
	return academy && move >= LS_A_TL2BR && move <= LS_A_FLIP_SLASH;
}

inline saberMoveName_t AttackBounceMP( bool academy, saberMoveName_t move, bool held, int forward, int right,
									   unsigned &seed ) {
	if ( move >= LS_T1_BR__R || move <= LS_READY ) {
		return LS_NONE;
	}
	const saberQuadrant_t from = saberMoveData[ move ].startQuad;
	if ( StartBounceMP( academy, move ) ) {
		// Academy plays the recoil before asking for the next command.
		return SaberBounceForAttack( from );
	}
	if ( !held ) {
		return SaberBounceReturn( from );
	}
	saberQuadrant_t to = SaberStrikeDirection( forward, right, SABER_R );
	while ( to == from ) {
		// PM_irand_timesync changes only the repeated quadrant.
		to = static_cast<saberQuadrant_t>( ChainDrawMP( seed, SABER_BR, SABER_BL ) );
	}
	return transitionMove[ from ][ to ];
}

inline saberMoveName_t ReleasedBounceMP( bool academy, saberMoveName_t move ) {
	// Reconciliation of a released swing cannot request another quadrant.
	unsigned seed = 0;
	return AttackBounceMP( academy, move, false, 0, 0, seed );
}

} // namespace jkx
