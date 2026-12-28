// Copyright (C) 2026 JKX
#pragma once
#include "../../movement/JumpAttack.h"
#include "../../weapon/SaberMoveData.h"

namespace jkx {

// Academy PM_WeaponLightsaber chooses the style's default kata after
// the mode-specific gesture checks. An equipped hilt can override it.
constexpr saberMoveName_t KataJK3( int style ) {
	switch ( style ) {
		case 1:
		case 5:
			return LS_A1_SPECIAL;
		case 2:
			return LS_A2_SPECIAL;
		case 3:
		case 4:
			return LS_A3_SPECIAL;
		case 6:
			return LS_DUAL_SPIN_PROTECT;
		case 7:
			return LS_STAFF_SOULCAL;
		default:
			return LS_NONE;
	}
}

// PM_PowerLevelForSaberAnim and G_PowerLevelForSaberAnim measure the
// opening from elapsed time and the finish from the torso time left.
// Arena defense adjusts the attack power separately for a struck saber.
constexpr int SaberMovePowerJK3( saberMoveName_t move, int style, int elapsed, int remaining, int fallback ) {
	// G_PowerLevelForSaberAnim's A1..D1 (etc.) ranges include the
	// linked transitions and deflections. Only transitionDamage enables
	// the former for attacks. Defense also queries these pose strengths.
	if ( ( move >= LS_A_TL2BR && move <= LS_A_T2B ) || ( move >= LS_S_TL2BR && move <= LS_D1_B_ ) ) {
		return style >= 5 ? 2 : style;
	}
	switch ( move ) {
		case LS_A_BACKSTAB:
			return elapsed >= 400 && remaining >= 450 ? 3 : 0;
		case LS_A_BACK:
			return remaining >= 500 ? 3 : 0;
		case LS_A_BACK_CR:
			return remaining >= 800 ? 3 : 0;
		case LS_A_LUNGE:
			return elapsed >= 150 && remaining >= 400 ? 3 : 0;
		case LS_A_JUMP_T__B_:
			return elapsed >= 550 && remaining >= 400 ? 3 : 0;
		case LS_JUMPATTACK_DUAL:
			return DualJumpWindow( elapsed, remaining ) ? 3 : 0;
		case LS_A_BACKFLIP_ATK:
			return elapsed >= 200 && remaining > 1200 ? 3 : 0;
		case LS_LEAP_ATTACK:
			return elapsed <= 200 ? 3 : 0;
		case LS_STABDOWN:
		case LS_STABDOWN_DUAL:
			return remaining <= 900 ? 3 : 0;
		case LS_STABDOWN_STAFF:
			return remaining <= 850 ? 3 : 0;
		case LS_STAFF_SOULCAL:
			return elapsed >= 600 && remaining >= 650 ? 3 : 0;
		case LS_A1_SPECIAL:
			return elapsed >= 200 && remaining >= 600 ? 3 : 0;
		case LS_A2_SPECIAL:
			return elapsed >= 200 && remaining >= 300 ? 3 : 0;
		case LS_A3_SPECIAL:
			return elapsed >= 200 && remaining >= 700 ? 3 : 0;
		case LS_PULL_ATTACK_STAB:
			return remaining >= 1000 ? 3 : 0;
		case LS_PULL_ATTACK_SWING:
			return elapsed >= 650 && remaining >= 500 ? 3 : 0;
		case LS_SPINATTACK_ALORA:
			return elapsed >= 250 && remaining >= 900 ? 3 : 0;
		case LS_DUAL_FB:
		case LS_DUAL_LR:
			return elapsed >= 250 && remaining >= 250 ? 3 : 0;
		default:
			return fallback;
	}
}

} // namespace jkx
