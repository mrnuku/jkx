// Copyright (C) 2026 JKX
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
	return ( style == 6 || style == 7 ) && move == LS_READY && forward > 0 && !right && attack && jump &&
		   verticalSpeed >= 0.0f && !busy && power >= saberAltAttackPowerFB;
}

constexpr int saberAltAttackPowerLR = 10;
constexpr int saberKataPowerMP		= 50;

constexpr bool StaffJumpMP( int move ) {
	return move == LS_JUMPATTACK_STAFF_LEFT || move == LS_JUMPATTACK_STAFF_RIGHT;
}

constexpr bool KickMP( int move ) {
	return move >= LS_KICK_F && move <= LS_KICK_L_AIR;
}

// PM_KickMoveForConditions gives side input priority. Both releases
// of the Academy MP code disable the no-input multi-target branch.
constexpr saberMoveName_t KickForInputMP( int forward, int right, bool grounded, bool flipping, float distance,
										  float vertical, bool melee ) {
	const int move = right	   ? ( right > 0 ? LS_KICK_R : LS_KICK_L )
					 : forward ? ( forward > 0 ? LS_KICK_F : LS_KICK_B )
							   : LS_NONE;
	if ( move == LS_NONE || grounded ) {
		return static_cast<saberMoveName_t>( move );
	}
	if ( !flipping && distance > 64.0f && distance > -vertical - 64.0f ) {
		return static_cast<saberMoveName_t>( move + LS_KICK_F_AIR - LS_KICK_F );
	}
	// Only the staff can finish a ground kick on a short descent.
	return !melee && distance <= 128.0f && vertical < 0.0f ? static_cast<saberMoveName_t>( move ) : LS_NONE;
}

constexpr saberMoveName_t KataGestureMP( int style, int move, bool secondary, bool grounded, bool both, int forward,
										 int right, int up ) {
	if ( secondary || !grounded || !both || forward || right || up > 0 ||
		 ( move != LS_READY && ( move < LS_S_TL2BR || move > LS_S_T2B ) ) ) {
		return LS_NONE;
	}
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

constexpr saberMoveName_t KataForInputMP( int style, int move, bool secondary, bool grounded, bool both, int forward,
										  int right, int up, int power ) {
	return power < saberKataPowerMP ? LS_NONE
									: KataGestureMP( style, move, secondary, grounded, both, forward, right, up );
}

constexpr saberMoveName_t ForwardGestureMP( int style, bool secondary, bool grounded, bool crouched, bool specialJump,
											float distance, float vertical ) {
	if ( !secondary && !specialJump && distance < 32.0f && vertical > 100.0f ) {
		if ( style == 2 ) {
			return LS_A_FLIP_SLASH;
		}
		if ( style == 3 ) {
			return LS_A_JUMP_T__B_;
		}
	}
	if ( grounded && crouched ) {
		if ( style == 1 ) {
			return LS_A_LUNGE;
		}
		if ( !secondary && ( style == 6 || style == 7 ) ) {
			return style == 6 ? LS_SPINATTACK_DUAL : LS_SPINATTACK;
		}
	}
	return LS_NONE;
}

constexpr saberMoveName_t ForwardSpecialMP( int style, bool secondary, bool grounded, bool crouched, bool specialJump,
											float distance, float vertical, int power ) {
	return power < saberAltAttackPowerFB
			   ? LS_NONE
			   : ForwardGestureMP( style, secondary, grounded, crouched, specialJump, distance, vertical );
}

constexpr bool BackflipMP( int style, int jumpRank, bool jump, bool recovering, float vertical, float distance ) {
	return style == 7 && jumpRank > 1 && jump && !recovering && vertical >= 0 && distance <= 40.0f;
}

constexpr bool StabDownMP( int move ) {
	return move >= LS_STABDOWN && move <= LS_STABDOWN_DUAL;
}

constexpr saberMoveName_t HiltSpecialMP( saberMoveName_t move, int replacement ) {
	if ( replacement < 0 ) {
		return move;
	}
	// LS_NONE explicitly cancels. The ordinary overhead fallback belongs
	// to attack selection, without the cancelled leap's impulse or cost.
	return replacement > LS_READY && replacement != LS_A_T2B && replacement < LS_MOVE_MAX
			   ? static_cast<saberMoveName_t>( replacement )
			   : LS_NONE;
}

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

constexpr bool LockSaberAnglesMP( int move, int remaining, bool airborne ) {
	return move == LS_A_JUMP_T__B_ || move == LS_A_LUNGE || move == LS_A_BACK_CR || move == LS_A_BACK ||
		   move == LS_A_BACKSTAB || move == LS_ROLL_STAB || move == LS_SPINATTACK || move == LS_SPINATTACK_DUAL ||
		   ( StabDownMP( move ) && remaining < 800 ) ||
		   ( airborne && ( ButterflyJK3MP( move ) || StaffJumpMP( move ) || move == LS_JUMPATTACK_DUAL ) );
}

constexpr bool FlipTurnMP( int move, int remaining ) {
	return ( move == LS_A_FLIP_STAB || move == LS_A_FLIP_SLASH ) && remaining < 1600 && remaining > 900;
}

constexpr bool HeldMoveAllowedMP( int index, int style, bool academy ) {
	return index <= LS_REFLECT_LL ||
		   ( academy &&
			 ( index == LS_ROLL_STAB || KataAttackJK3MP( index ) || KickMP( index ) || StabDownMP( index ) ||
			   ( index >= LS_SWOOP_ATTACK_RIGHT && index <= LS_TAUNTAUN_ATTACK_LEFT ) || StaffJumpMP( index ) ||
			   index == LS_A_BACKFLIP_ATK || index == LS_SPINATTACK || index == LS_SPINATTACK_DUAL ||
			   ( style == 6 && ( index == LS_JUMPATTACK_DUAL || MirrorAttackJK3MP( index ) ) ) ||
			   ( style == 7 && ButterflyJK3MP( index ) ) ) );
}
} // namespace jkx
