#pragma once
#include "../movement/JumpAttack.h"
#include "../movement/Movement.h"
#include "../weapon/SaberMoveData.h"
#include "../weapon/RollStab.h"

namespace jkx {

// PM_SaberAttackForMovement checks the forward dual attack before the
// ordinary downward cut. Even rank-zero levitation can perform this move.
constexpr bool DualJumpAttackJK3MP( int style, saberMoveName_t move, int forward, int right, bool attack, bool jump,
									float verticalSpeed, bool busy, int power ) {
	return style == 6 && move == LS_READY && forward > 0 && !right && attack && jump && verticalSpeed >= 0.0f &&
		   !busy && power >= saberAltAttackPowerFB;
}

constexpr int saberAltAttackPowerLR = 10;

constexpr bool ButterflyJK3MP( int move ) {
	return move == LS_BUTTERFLY_LEFT || move == LS_BUTTERFLY_RIGHT;
}

constexpr bool AerialAttackJK3MP( int move ) {
	return move == LS_JUMPATTACK_ARIAL_LEFT || move == LS_JUMPATTACK_ARIAL_RIGHT;
}

constexpr bool CartwheelJK3MP( int move ) {
	return ButterflyJK3MP( move ) || AerialAttackJK3MP( move );
}

// PM_SaberAttackForMovement tests lateral input before forward. Both
// ordinary directions always choose the aerial variant in Raven MP.
constexpr saberMoveName_t CartwheelAttackJK3MP( int style, int paired, int right, bool attack, bool jumping,
												float verticalSpeed, float distance, int power ) {
	if ( ( paired && paired != style ) || !right || !attack || !jumping || verticalSpeed <= 20.0f ||
		 distance >= 70.0f || power < saberAltAttackPowerLR ) {
		return LS_NONE;
	}
	if ( style == 7 ) {
		return right > 0 ? LS_BUTTERFLY_RIGHT : LS_BUTTERFLY_LEFT;
	}
	return right > 0 ? LS_JUMPATTACK_ARIAL_RIGHT : LS_JUMPATTACK_ARIAL_LEFT;
}

constexpr float CartwheelLiftJK3MP( saberMoveName_t move ) {
	return move == LS_BUTTERFLY_LEFT ? 250.0f : move == LS_JUMPATTACK_ARIAL_RIGHT ? 300.0f : 350.0f;
}

struct butterflyMotion_t {
	int right;
	int lift;
};

// PM_CmdForSaberMoves forces the strafe on both staff clips. Only a
// grounded player can take the second jump, at a different pose per side.
constexpr butterflyMotion_t ButterflyMotionJK3MP( saberMoveName_t move, int remaining ) {
	const bool left = move == LS_BUTTERFLY_LEFT;
	const bool jump = left ? remaining >= 1200 && remaining < 1400 : remaining >= 1700 && remaining < 1800;
	return { remaining > 450 ? ( left ? -127 : 127 ) : 0, jump ? ( left ? 350 : 250 ) : 0 };
}

constexpr bool MirrorAttackJK3MP( int move ) {
	return move == LS_DUAL_LR || move == LS_DUAL_FB;
}

constexpr bool KataAttackJK3MP( int move ) {
	return move >= LS_DUAL_SPIN_PROTECT && move <= LS_A3_SPECIAL;
}

struct kataMotionMP_t {
	int forward;
	int up;
	int lift;
};

// PM_MoveForKata keys the bursts to the remaining legs timer. During
// the staff roll exit the player may still move forward, never backward.
constexpr kataMotionMP_t KataMotionJK3MP( saberMoveName_t move, int remaining, int forward ) {
	if ( move == LS_STAFF_SOULCAL ) {
		if ( CanRollFromSoulCal( remaining ) ) {
			return { forward > 0 ? forward : 0, -127, 0 };
		}
		return { remaining >= 2750 ? 64 : 0, 0, remaining >= 2650 && remaining < 2850 ? 250 : 0 };
	}
	const bool medium =
		move == LS_A2_SPECIAL && ( ( remaining > 2300 && remaining < 2700 ) || ( remaining > 500 && remaining < 900 ) );
	const bool strong = move == LS_A3_SPECIAL && remaining > 1000 && remaining < 1700;
	return { medium || strong ? 127 : 0, 0, 0 };
}

constexpr saberMoveName_t MirrorCutJK3MP( saberMoveName_t cut, int style, bool restricted, bool special ) {
	if ( style != 6 || restricted || special ) {
		return LS_NONE;
	}
	if ( cut == LS_A_R2L || cut == LS_S_R2L || cut == LS_A_L2R || cut == LS_S_L2R ) {
		return LS_DUAL_LR;
	}
	return cut == LS_A_T2B || cut == LS_S_T2B || cut == LS_A_BACK || cut == LS_A_BACK_CR ? LS_DUAL_FB : LS_NONE;
}

constexpr bool HeldMoveAllowedMP( int index, int style, bool academy ) {
	return index <= LS_REFLECT_LL ||
		   ( academy && ( index == LS_ROLL_STAB || KataAttackJK3MP( index ) ||
						  ( style == 6 && ( index == LS_JUMPATTACK_DUAL || MirrorAttackJK3MP( index ) ) ) ||
						  ( style == 7 && ButterflyJK3MP( index ) ) ) );
}
} // namespace jkx
