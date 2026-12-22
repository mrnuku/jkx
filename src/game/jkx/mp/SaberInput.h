#pragma once
#include "../weapon/SaberMoveData.h"

namespace jkx {
// PmoveSingle clears all input for the rear and aerial attacks. The
// lunge drives forward until the last 500 ms of its leg animation.
// Academy also holds the actor in place during mirrored dual attacks.
constexpr bool SpecialSaberInput( saberMoveName_t move, int start, int end, int now, int &forward,
								  bool academy = false ) {
	const bool mirrored = academy && ( move == LS_DUAL_LR || move == LS_DUAL_FB );
	if ( ( !mirrored && ( move < LS_A_BACKSTAB || move > LS_A_FLIP_SLASH ) ) || now <= start || now >= end ) {
		return false;
	}
	forward = move == LS_A_LUNGE && end - now > 500 ? 127 : 0;
	return true;
}

constexpr saberMoveName_t RearSaberAttack( int style, bool crouch, bool clientHit ) {
	if ( !clientHit ) {
		return LS_NONE;
	}
	if ( style < 2 || style == 7 ) {
		return LS_A_BACKSTAB;
	}
	return crouch ? LS_A_BACK_CR : LS_A_BACK;
}
}
