#pragma once

#include "../weapon/SaberMoveData.h"

namespace jkx {
constexpr int AttackChainCountMP( int count, saberMoveName_t move, bool academy ) {
	if ( move == LS_READY || ( academy && ( move == LS_A_FLIP_STAB || move == LS_A_FLIP_SLASH ) ) ) {
		return 0;
	}
	if ( ( move >= LS_A_TL2BR && move <= LS_A_FLIP_SLASH ) ||
		 ( academy && move >= LS_JUMPATTACK_CART_LEFT && move < LS_MOVE_MAX ) ) {
		++count;
	}
	return count > 16 ? 16 : count;
}

// PM_irand_timesync advances even for a one-value range. Keep a command-local
// cursor so prediction can replay the draw without changing the user command.
constexpr int ChainDrawMP( unsigned &seed, int low, int high ) {
	seed = 69069u * seed + 1u;
	return low + int( ( ( seed & 65535u ) * ( high - low ) ) >> 16 );
}

inline bool SaberKataDoneMP( bool academy, int style, int count, bool mounted, saberMoveName_t current,
							 saberMoveName_t requested, unsigned &seed ) {
	if ( academy && mounted && count > 0 ) {
		return true;
	}
	if ( academy && style >= 4 ) {
		return false;
	}
	if ( style >= 3 ) {
		if ( !academy || current == LS_NONE || requested == LS_NONE ) {
			return count > ChainDrawMP( seed, 0, 1 );
		}
		return count > ChainDrawMP( seed, 2, 3 ) ||
			   !StrongChainMomentum(
				   count, SaberChainAngle( saberMoveData[ current ].endQuad, saberMoveData[ requested ].startQuad ) );
	}
	if ( academy && requested >= LS_A_TL2BR && requested <= LS_A_TR2BL ) {
		const int tolerance = style == 1 ? 5 : 3;
		if ( count >= tolerance && ChainDrawMP( seed, 1, count ) > tolerance ) {
			return true;
		}
	}
	return style == 2 && count > ChainDrawMP( seed, 2, 5 );
}

inline saberMoveName_t SaberSuccessorMP( bool academy, int style, int count, bool mounted, saberMoveName_t current,
										 bool held, saberMoveName_t requested, unsigned seed ) {
	const saberMoveData_t &data = saberMoveData[ current ];
	if ( current >= LS_S_TL2BR && current <= LS_S_T2B ) {
		return static_cast<saberMoveName_t>( LS_A_TL2BR + ( current - LS_S_TL2BR ) );
	}
	if ( current >= LS_T1_BR__R && current <= LS_T1_BL__L ) {
		return data.chainAttack;
	}
	const bool strike = current >= LS_A_TL2BR && current <= LS_A_T2B;
	const bool bounce = current >= LS_B1_BR && current <= LS_D1_BL;
	if ( !held ) {
		if ( strike ) {
			return static_cast<saberMoveName_t>( LS_R_TL2BR + ( current - LS_A_TL2BR ) );
		}
		return bounce ? data.chainIdle : LS_READY;
	}
	if ( current >= LS_PARRY_UP && current <= LS_REFLECT_LL ) {
		// Outcast answers high parries from the opposite upper quadrant.
		switch ( data.endQuad ) {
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
				break;
		}
	}
	if ( academy && SaberInBrokenParry( current ) ) {
		return LS_READY;
	}
	if ( !academy && SaberKataDoneMP( false, style, count, mounted, current, LS_NONE, seed ) ) {
		return data.chainIdle;
	}
	if ( bounce && requested == LS_NONE ) {
		requested = SaberKataDoneMP( academy, style, count, mounted, current, data.chainAttack, seed )
						? data.chainIdle
						: data.chainAttack;
	}
	if ( academy ) {
		if ( bounce && saberMoveData[ requested ].startQuad == data.endQuad ) {
			requested = data.chainAttack;
		}
		if ( SaberKataDoneMP( true, style, count, mounted, current, requested, seed ) ) {
			return data.chainIdle;
		}
	}
	if ( requested < LS_A_TL2BR || requested > LS_A_T2B ) {
		return requested == LS_NONE ? LS_READY : requested;
	}
	if ( current == LS_READY ) {
		return static_cast<saberMoveName_t>( LS_S_TL2BR + ( requested - LS_A_TL2BR ) );
	}
	// Academy asks again inside PM_SaberAnimTransitionAnim for a repeated cut.
	if ( academy && current == requested && SaberKataDoneMP( true, style, count, mounted, current, requested, seed ) ) {
		return data.chainIdle;
	}
	if ( strike || ( current >= LS_R_TL2BR && current <= LS_R_T2B ) ||
		 ( academy &&
		   ( ( current >= LS_D1_BR && current <= LS_D1_B_ ) || ( current >= LS_K1_T_ && current <= LS_K1_BL ) ) ) ) {
		const saberMoveName_t transition = transitionMove[ data.endQuad ][ saberMoveData[ requested ].startQuad ];
		if ( transition != LS_NONE ) {
			return transition;
		}
	}
	return requested;
}
}
