#pragma once
#include "../movement/JumpAttack.h"
#include "../weapon/SaberMoveData.h"

namespace jkx {
constexpr int saberAltAttackPowerFB = 25;

// PM_SaberAttackForMovement checks the forward dual attack before the
// ordinary downward cut. Even rank-zero levitation can perform this move.
constexpr bool DualJumpAttackJK3MP( int style, saberMoveName_t move, int forward, int right, bool attack, bool jump,
									float verticalSpeed, bool busy, int power ) {
	return style == 6 && move == LS_READY && forward > 0 && !right && attack && jump && verticalSpeed >= 0.0f &&
		   !busy && power >= saberAltAttackPowerFB;
}

constexpr bool HeldMoveAllowedMP( int index, int style, bool academy ) {
	return index <= LS_REFLECT_LL || ( academy && style == 6 && index == LS_JUMPATTACK_DUAL );
}
} // namespace jkx
