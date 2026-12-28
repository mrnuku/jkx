// Copyright (C) 2026 JKX
#pragma once
#include "../jk2mp/SaberContact.h"
#include "Arm.h"
#include "SaberAttack.h"

namespace jkx {
int SaberDamageModeJK3MP( );
int SaberAttackDamageJK3MP( int damage );
void RecordSaberWoundJK3MP( int time, saberContact_t contact, int &idleWound, int &attackWound );

// CheckSaberDamage tests the idle threshold once. The server multiplier
// truncates to integer damage before the hilt multiplier rounds up.
constexpr int SaberAttackDamageJK3MP( int damage, float scale ) {
	return damage > 1 ? int( damage * scale ) : damage;
}

constexpr int ReplayMaskJK3MP( int primary, int secondary, bool leftBroken, bool mounted ) {
	return ( primary & 255 ) | ( leftBroken || mounted ? 0 : ( secondary & 255 ) << 8 );
}

// G_PowerLevelForSaberAnim uses time left on the torso for the end
// windows and nominal clip length minus that timer for the opening.
constexpr int SaberPowerJK3MP( saberMoveName_t move, int style, int elapsed, int remaining ) {
	// G_PowerLevelForSaberAnim's A1..D1 (etc.) ranges include the
	// linked transitions and deflections. Only transitionDamage enables
	// the former for attacks. Defense also queries these pose strengths.
	if ( ( move >= LS_A_TL2BR && move <= LS_A_T2B ) || ( move >= LS_S_TL2BR && move <= LS_D1_B_ ) ) {
		return style >= 5 ? 2 : style;
	}
	if ( move >= LS_V1_BR && move <= LS_REFLECT_LL ) {
		return 1;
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
			return elapsed >= 600 && remaining > 1000 ? 3 : 0;
		case LS_A_FLIP_STAB:
			return elapsed > 300 && remaining > 1300 ? 3 : 0;
		case LS_ROLL_STAB:
			return elapsed <= 400 ? 3 : 0;
		case LS_JUMPATTACK_DUAL:
			return ( elapsed >= 400 && remaining >= 1450 ) || ( elapsed >= 1100 && remaining >= 400 ) ? 3 : 0;
		case LS_BUTTERFLY_LEFT:
		case LS_BUTTERFLY_RIGHT:
		case LS_JUMPATTACK_STAFF_LEFT:
		case LS_JUMPATTACK_STAFF_RIGHT:
		case LS_SWOOP_ATTACK_RIGHT:
		case LS_SWOOP_ATTACK_LEFT:
		case LS_TAUNTAUN_ATTACK_RIGHT:
		case LS_TAUNTAUN_ATTACK_LEFT:
		case LS_UPSIDE_DOWN_ATTACK:
			return 3;
		case LS_A_BACKFLIP_ATK:
			return elapsed >= 200 && remaining > 1200 ? 3 : 0;
		case LS_SPINATTACK_DUAL:
			return elapsed > 200 ? 2 : 0;
		case LS_SPINATTACK:
			return elapsed >= 500 && remaining > 500 ? 2 : 0;
		case LS_LEAP_ATTACK:
			return elapsed <= 200 ? 3 : 0;
		case LS_STABDOWN:
		case LS_STABDOWN_DUAL:
			return remaining <= 900 ? 3 : 0;
		case LS_STABDOWN_STAFF:
			return remaining <= 850 ? 3 : 0;
		case LS_DUAL_SPIN_PROTECT:
			return elapsed >= 250 && remaining >= 650 ? 3 : 0;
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
			return 0;
	}
}

constexpr bool SaberSpecialContactJK3MP( saberMoveName_t move ) {
	// BG_SaberInSpecial includes every Academy addition to the Outcast table.
	return ( move >= LS_A_BACKSTAB && move <= LS_A_FLIP_SLASH ) ||
		   ( move >= LS_JUMPATTACK_CART_LEFT && move <= LS_HILT_BASH );
}

// SaberAttacking needs a firing, unblocked cut. Specials qualify independently.
constexpr saberMoveName_t SaberContactMoveJK3MP( saberMoveName_t move, bool firing ) {
	return !firing && move >= LS_A_TL2BR && move <= LS_A_T2B ? LS_READY : move;
}

constexpr bool SaberAttackContactJK3MP( saberMoveName_t move ) {
	return ( move >= LS_A_TL2BR && move <= LS_A_T2B ) || SaberSpecialContactJK3MP( move );
}

// CheckSaberDamage doubles the trace rate in faster modes. Only the
// return can nick a target in mode one, while mode two permits idle hits.
constexpr float SaberRateJK3MP( saberMoveName_t move, int mode, int power, bool duelOrSiege, int time, int attackWound,
								int idleWound, bool transition = false, int realistic = 0 ) {
	if ( time <= attackWound ) {
		return 0.0f;
	}
	if ( transition || SaberAttackContactJK3MP( move ) ) {
		// WP_SaberDamageTrace selects the override before the faster-mode multiplier.
		if ( realistic ) {
			const float rate = realistic > 1 ? 25.0f : power == 2 ? 5.0f : power == 0 || power == 1 ? 2.5f : 10.0f;
			return duelOrSiege ? rate : rate * 2.0f;
		}
		// Raven caps the two easy spin attacks even outside their power windows.
		const bool spin = move == LS_SPINATTACK_DUAL || move == LS_SPINATTACK;
		return ( duelOrSiege ? 2.5f : 5.0f ) * ( spin ? 1 : power );
	}
	return time > idleWound && ( mode == 2 || ( move >= LS_R_TL2BR && move <= LS_R_T2B ) ) ? 1.0f : 0.0f;
}

constexpr float SaberRayDamageJK3MP( float rate, float length, float fraction ) {
	// Raven approximates penetration by the fraction left at first contact.
	// The extrapolated reach affects the fraction, never the swept length.
	if ( rate <= 1.0f ) {
		return rate;
	}
	return rate * length * ( fraction >= 1.0f ? 1.0f : 1.0f - fraction ) * 0.1f * 0.33f;
}

// PM_InSaberAnim ends at BOTH_H1_S1_BR. The dual and staff defensive
// clips follow that boundary, as do the named special attacks.
constexpr float InjuredSaberRateJK3MP( saberMoveName_t move, int style, int limbs ) {
	if ( !( ( move >= LS_A_TL2BR && move <= LS_A_T2B ) ||
			( move >= LS_S_TL2BR && move <= ( style >= 6 ? LS_D1_B_ : LS_REFLECT_LL ) ) ) ) {
		return 1.0f;
	}
	return ( limbs & ARM_RIGHT ) ? 0.5f : ( limbs & ARM_LEFT ) ? 0.65f : 1.0f;
}

constexpr int InjuredSaberDamageJK3MP( int damage, int limbs ) {
	if ( !limbs || damage <= 1 ) {
		return damage;
	}
	// Raven preserves the distinction between an attack and an idle touch.
	const int reduced = int( damage * 0.3 );
	return reduced <= 1 ? 2 : reduced;
}

// G_GetAttackDamage uses remaining torso time. The controller already scales the duration.
constexpr int AttackDamageJK3MP( int duration, int remaining, int maximum, float peak, int minimum = 2 ) {
	if ( duration <= 0 ) {
		return minimum;
	}
	const float point  = remaining / ( duration * ( 1.0f - peak ) );
	const int	damage = int( maximum * ( point > 1.0f ? 2.0f - point : point ) );
	return damage < minimum ? minimum : damage;
}

constexpr int SaberTraceDamageJK3MP( saberMoveName_t move, int style, int time, int start, int end, int attackWound,
									 int idleWound, bool transition = false ) {
	if ( time <= attackWound ) {
		return 0;
	}
	if ( !transition && !SaberAttackContactJK3MP( move ) ) {
		return time > idleWound ? 1 : 0;
	}
	const int duration	= end - start;
	const int remaining = end - time;
	const bool special	 = SaberSpecialContactJK3MP( move );
	const bool back		 = move >= LS_A_BACKSTAB && move <= LS_A_BACK_CR;
	const bool spin		 = move == LS_SPINATTACK_DUAL || move == LS_SPINATTACK;
	const bool flip		 = move == LS_A_FLIP_STAB || move == LS_A_FLIP_SLASH;
	const bool kata		 = move >= LS_DUAL_SPIN_PROTECT && move <= LS_A3_SPECIAL;
	if ( ( move >= LS_KICK_F && move <= LS_KICK_L_AIR ) || move == LS_HILT_BASH ) {
		return 2;
	}
	// CheckSaberDamage applies the style's damage first, then a second
	// ramp for most specials. Back attacks explicitly skip the second pass.
	int damage = 35;
	if ( style == 6 || style == 7 ) {
		if ( spin ) {
			damage = 10;
		} else if ( kata ) {
			damage = style == 6 ? 90 : AttackDamageJK3MP( duration, remaining, 70, 0.5f, 60 );
		} else {
			damage = AttackDamageJK3MP( duration, remaining, special ? 90 : 70, 0.5f );
		}
	} else if ( back && style >= 1 && style <= 3 ) {
		damage = AttackDamageJK3MP( duration, remaining, style == 2 ? 25 : 30, 0.5f );
	} else if ( style == 3 ) {
		damage = !special				   ? AttackDamageJK3MP( duration, remaining, 120, 0.5f )
				 : move == LS_A_JUMP_T__B_ ? AttackDamageJK3MP( duration, remaining, 180, 0.65f )
										   : 100;
	} else if ( style == 2 ) {
		damage = flip ? AttackDamageJK3MP( duration, remaining, 80, 0.5f ) : 60;
	} else if ( style == 1 && move == LS_A_LUNGE ) {
		damage = AttackDamageJK3MP( duration, remaining, 30, 0.3f );
	}
	if ( !special || back ) {
		return damage;
	}
	if ( move == LS_A_JUMP_T__B_ ) {
		return damage + 5;
	}
	if ( move == LS_A_LUNGE ) {
		return remaining <= duration * 0.4f ? 2 : damage + 2;
	}
	if ( flip ) {
		return damage + 5 <= 40 || remaining <= duration * 0.4f ? 2 : damage + 5;
	}
	if ( spin ) {
		return AttackDamageJK3MP( duration, remaining, damage + 3, 0.5f ) + 10;
	}
	return AttackDamageJK3MP( duration, remaining, damage + 5, 0.5f, 5 );
}

constexpr int SaberBodyDamageJK3MP( saberMoveName_t move, int damage, bool wieldingSaber, bool siege, int mode ) {
	if ( damage <= 1 ) {
		return damage;
	}
	if ( !wieldingSaber ) {
		return damage * 3 / 2;
	}
	if ( mode || siege || SaberSpecialContactJK3MP( move ) ) {
		return damage;
	}
	return damage == 35 ? 24 : damage / 2;
}

constexpr void RecordSaberWoundJK3MP( int time, saberContact_t contact, int &idleWound, int &attackWound, int mode,
									  int idleDelay = 350, int woundDelay = 0 ) {
	if ( contact != saberContact_t::MISS ) {
		idleWound = time + idleDelay;
		// Only the blade-on-blade branch applies the wound cvar. A body
		// parry only marks idle contact, and a timed body hit uses 100 ms.
		if ( contact == saberContact_t::CLASH ) {
			attackWound = time + woundDelay;
		} else if ( contact == saberContact_t::HIT && !mode ) {
			attackWound = time + 100;
		}
	}
}
} // namespace jkx
