// Copyright (C) 2026 JKX
#pragma once
#include "../../weapon/SaberMoveData.h"

namespace jkx {
constexpr bool OverheadCutSP( bool academy, float facing, float distance, float eyeHeight, bool down, bool crouch ) {
	return facing > 0.65f && ( academy ? distance <= 64.0f && ( eyeHeight <= 20.0f || down || crouch ) : down );
}

constexpr bool FastRearStabSP( int style, bool academy ) {
	return style == 1 || ( academy && style == 7 );
}

constexpr bool RearCutSP( saberMoveName_t move ) {
	return move == LS_A_BACKSTAB || move == LS_A_BACK || move == LS_A_BACK_CR;
}

// G_CheckClampUcmd retains forward control during an airborne leap.
// Back attacks remove only horizontal input, leaving the crouch intact.
constexpr int SaberForwardSP( saberMoveName_t move, int remaining, bool grounded, int forward ) {
	if ( move == LS_A_LUNGE ) {
		return remaining > 500 ? 127 : 0;
	}
	return RearCutSP( move ) || ( move == LS_A_JUMP_T__B_ && grounded ) ? 0 : forward;
}

constexpr bool LocksSaberAimSP( saberMoveName_t move, bool academy ) {
	return RearCutSP( move ) ||
		   ( academy && ( move == LS_DUAL_LR || move == LS_DUAL_FB || move == LS_DUAL_SPIN_PROTECT ) );
}

constexpr bool KataForwardSpeedJK3( saberMoveName_t move, int forward ) {
	return forward == 64 && ( move == LS_A2_SPECIAL || move == LS_A3_SPECIAL );
}

// Academy rolls against offense rather than the equipped stance.
constexpr int QuadrantChoicesSP( bool academy, int style, int offense ) {
	return academy ? ( offense > 0 ? offense : 1 ) : style;
}
}
