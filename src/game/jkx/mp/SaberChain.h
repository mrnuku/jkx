// Copyright (C) 2026 JKX
#pragma once

#include "SaberGuard.h"

namespace jkx {
constexpr bool SaberMoveAttackMP( saberMoveName_t move, bool academy ) {
	return ( move >= LS_A_TL2BR && move <= LS_A_FLIP_SLASH ) ||
		   ( academy && move >= LS_JUMPATTACK_CART_LEFT && move < LS_MOVE_MAX );
}

// PM_SetSaberMove suppresses EV_SABER_ATTACK for individual Academy kicks.
// Kick combinations still get the swing event.
constexpr bool SaberSwingEventMP( bool academy, saberMoveName_t current, saberMoveName_t move, bool special ) {
	if ( current == move || ( academy && ( ( move >= LS_KICK_F && move <= LS_KICK_L ) ||
										   ( move >= LS_KICK_F_AIR && move <= LS_KICK_L_AIR ) ) ) ) {
		return false;
	}
	return SaberMoveAttackMP( move, academy ) || special;
}

constexpr int AttackChainCountMP( int count, saberMoveName_t move, bool academy ) {
	if ( move == LS_READY || ( academy && ( move == LS_A_FLIP_STAB || move == LS_A_FLIP_SLASH ) ) ) {
		return 0;
	}
	if ( SaberMoveAttackMP( move, academy ) ) {
		++count;
	}
	return count > 16 ? 16 : count;
}

constexpr bool SaberKataDoneMP( bool academy, int style, int count, bool mounted, saberMoveName_t current,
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
										 bool held, saberMoveName_t requested, unsigned &seed ) {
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
		const saberMoveName_t counter = ParryCounterMP( academy, data.endQuad );
		if ( counter != LS_NONE ) {
			return counter;
		}
	}
	if ( academy && SaberInBrokenParryMP( academy, current ) ) {
		return LS_READY;
	}
	if ( !academy && SaberKataDoneMP( false, style, count, mounted, current, LS_NONE, seed ) ) {
		return data.chainIdle;
	}
	if ( !academy && current == LS_READY && requested == LS_NONE ) {
		requested = NeutralCommandJK2MP( seed );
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
