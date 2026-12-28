// Copyright (C) 2026 JKX
#pragma once
#include "../../weapon/SaberMoveData.h"
#include "../../movement/JumpAttack.h"

class idPlayer;

namespace jkx {
int SaberStyleJK3( const idPlayer &actor );
int ReleaseFallJK3( const char *clip );

// WP_SaberInitBladeData keeps a selection across levels. Without one,
// Kyle and Jaden have different defaults. Jaden checks fast before strong.
constexpr int InitialSingleStyleJK3( int selected, int known ) {
	if ( selected >= 1 && selected <= 3 ) {
		return selected;
	}
	return ( known & ( 1 << 1 ) ) ? 1 : ( known & ( 1 << 3 ) ) ? 3 : 2;
}

// G_MinGetUpTime gives the special falls 200 ms. G_CheckClampUcmd
// still clears the thrown player's input until the final 100 ms.
constexpr int ReleaseGetUpLeadJK3( bool thrown ) {
	return thrown ? 100 : 200;
}

// PM_WeaponLightsaber checks the timer. WP_SabersCheckLock rejects the
// protected torso pose itself, even during the last frame of its release.
constexpr bool SaberPoseBlockedJK3( bool locked, bool timed, bool enteringLock ) {
	return locked && ( timed || enteringLock );
}

// Academy SP bg_panimate.cpp PM_PowerLevelForSaberAnim. Both times are in game milliseconds.
inline int SaberPowerJK3( saberMoveName_t move, int style, int elapsed, int remaining ) {
	if ( move >= LS_KICK_F && move <= LS_KICK_L_AIR ) {
		return 0;
	}
	if ( move >= LS_PARRY_UP && move <= LS_REFLECT_LL ) {
		return style == 3 || style == 4 ? 3 : ( style == 1 ? 1 : 2 );
	}
	if ( move >= LS_K1_T_ && move < LS_PARRY_UP ) {
		return 3;
	}
	if ( move >= LS_V1_BR && move < LS_K1_T_ ) {
		return move < LS_H1_T_ ? 1 : 0;
	}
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
		case LS_A_FLIP_SLASH:
			return elapsed >= 550 && remaining > 900 ? 3 : 0;
		case LS_A_FLIP_STAB:
			return elapsed > 250 && remaining > 1200 ? 3 : 0;
		case LS_JUMPATTACK_DUAL:
			return DualJumpWindow( elapsed, remaining ) ? 3 : 0;
		case LS_A_BACKFLIP_ATK:
			return elapsed >= 200 && remaining > 1200 ? 3 : 0;
		case LS_SPINATTACK_DUAL:
			return elapsed > 200 ? 3 : 0;
		case LS_SPINATTACK:
			return remaining > 500 && elapsed >= 500 ? 3 : 0;
		case LS_LEAP_ATTACK:
			return elapsed <= 200 ? 3 : 0;
		case LS_STABDOWN:
		case LS_STABDOWN_DUAL:
			return remaining <= 900 ? 3 : 0;
		case LS_STABDOWN_STAFF:
			return remaining <= 850 ? 3 : 0;
		case LS_DUAL_SPIN_PROTECT:
			return remaining >= 650 ? 3 : 0;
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
		case LS_HILT_BASH:
		case LS_NONE:
		case LS_READY:
		case LS_DRAW:
		case LS_PUTAWAY:
			return 0;
		default:
			return 3;
	}
}

// PM_SaberKataDone applies Force overrides before the primary hilt's chain limit.
enum class chainRule_t {
	Style,
	Continue,
	Recover
};

inline chainRule_t ChainRuleJK3( int count, int maxChain, bool rage, bool recovering ) {
	if ( recovering ) {
		return count ? chainRule_t::Recover : chainRule_t::Continue;
	}
	if ( rage || maxChain == -1 ) {
		return chainRule_t::Continue;
	}
	if ( maxChain ) {
		return count >= maxChain ? chainRule_t::Recover : chainRule_t::Continue;
	}
	return chainRule_t::Style;
}

// Raven's PM_SaberInAttack includes Academy specials, even kicks. They
// follow the Outcast move table in JKX instead of interrupting its indices.
constexpr bool AcademyAttack( saberMoveName_t move ) {
	return move >= LS_JUMPATTACK_CART_LEFT && move <= LS_HILT_BASH;
}

// PM_SaberStartTransAnim. The scepter penalty stacks with recovery. The
// recovery range ends before dual/staff parries, not before their attacks.
constexpr float SaberStartTransAnimJK3( saberMoveName_t move, int style, bool scepter, bool recovering ) {
	const bool swing = ( move >= LS_A_TL2BR && move <= LS_A_T2B ) || ( move >= LS_S_TL2BR && move <= LS_D1_B_ );
	const bool guard = move >= LS_V1_BR && move <= LS_REFLECT_LL;
	float	   rate	 = scepter && style == 6 && ( swing || guard ) ? 0.75f : 1.0f;
	if ( recovering && ( swing || ( guard && style < 6 ) ) ) {
		rate *= 0.75f;
	}
	return rate;
}

// WP_SabersDamageTrace restarts effect eligibility at blade zero of each hilt.
constexpr bool SaberBladeEffectsJK3( int index, bool grouped ) {
	return !grouped || index % 8 == 0;
}

// Academy G_CheckIncrementLockAnim. Mirrored clips may both advance toward a win.
inline bool IncrementLockJK3( int style, int opponent, bool top ) {
	return style == 6 || ( style == 7 && ( opponent < 6 || ( opponent == 7 && top ) ) );
}

inline bool AdvanceLockJK3( bool increment, bool peerIncrement, int strength, int frames, int peerFrames, int &frame,
							int &peerFrame ) {
	if ( strength < 0 ) {
		return false;
	}
	frame += increment ? strength : -strength;
	const int remaining = increment ? frames - frame : frame;
	if ( remaining <= 0 ) {
		return true;
	}
	peerFrame = peerIncrement ? remaining : peerFrames - remaining;
	return false;
}

// g_active.cpp G_CheckClampUcmd uses both time since entry and time left.
constexpr saberMotionJK3_t AttackMotionJK3( saberMoveName_t move, int elapsed, int remaining ) {
	switch ( move ) {
		case LS_JUMPATTACK_DUAL:
			return DualJumpMotion( elapsed, remaining );
		case LS_JUMPATTACK_STAFF_LEFT:
		case LS_JUMPATTACK_STAFF_RIGHT:
			return { elapsed >= 250 && remaining >= 100 ? 127 : 0, remaining >= 1700 && remaining < 1800 };
		case LS_BUTTERFLY_LEFT:
		case LS_BUTTERFLY_RIGHT:
			// The lateral butterflies use the same jump window without the forward push.
			return { 0, remaining >= 1700 && remaining < 1800 };
		case LS_DUAL_FB:
		case LS_DUAL_LR:
		case LS_DUAL_SPIN_PROTECT:
			return { 0, false };
		case LS_STAFF_SOULCAL:
			return { remaining >= 2750 ? 64 : 0, remaining >= 2650 && remaining < 2850 };
		case LS_A3_SPECIAL:
			return { elapsed >= 350 && elapsed < 1500 ? 64 : 0, false };
		case LS_A2_SPECIAL:
			return { remaining > 200 && ( elapsed < 750 || ( elapsed >= 1650 && elapsed < 2400 ) ) ? 64 : 0, false };
		default:
			return { -1, false };
	}
}

constexpr int SABER_KATA_COST = 50;

inline bool CanDoKataJK3( bool grounded, bool secondary, int forward, int right, int up, int power ) {
	return grounded && !secondary && forward >= 0 && !right && up <= 0 && power >= SABER_KATA_COST;
}

inline saberMoveName_t KataJK3( int style ) {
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
}
