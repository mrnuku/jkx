#pragma once
#include "../jk2mp/SaberContact.h"
#include "Arm.h"
#include "SaberAttack.h"

namespace jkx {
int SaberDamageModeJK3MP( );

// G_PowerLevelForSaberAnim uses time left on the torso for the end
// windows and nominal clip length minus that timer for the opening.
constexpr int SaberPowerJK3MP( saberMoveName_t move, int style, int elapsed, int remaining ) {
	if ( move >= LS_A_TL2BR && move <= LS_A_T2B ) {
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
			return elapsed >= 600 && remaining > 1000 ? 3 : 0;
		case LS_A_FLIP_STAB:
			return elapsed > 300 && remaining > 1300 ? 3 : 0;
		case LS_ROLL_STAB:
			return elapsed <= 400 ? 3 : 0;
		case LS_JUMPATTACK_DUAL:
			return ( elapsed >= 400 && remaining >= 1450 ) || ( elapsed >= 1100 && remaining >= 400 ) ? 3 : 0;
		case LS_BUTTERFLY_LEFT:
		case LS_BUTTERFLY_RIGHT:
			return 3;
		default:
			return 0;
	}
}

constexpr bool SaberSpecialContactJK3MP( saberMoveName_t move ) {
	return ( move >= LS_A_BACKSTAB && move <= LS_A_FLIP_SLASH ) || move == LS_ROLL_STAB || move == LS_JUMPATTACK_DUAL ||
		   ButterflyJK3MP( move );
}

constexpr bool SaberAttackContactJK3MP( saberMoveName_t move ) {
	return ( move >= LS_A_TL2BR && move <= LS_A_T2B ) || SaberSpecialContactJK3MP( move );
}

// CheckSaberDamage doubles the trace rate in faster modes. Only the
// return can nick a target in mode one, while mode two permits idle hits.
constexpr float SaberRateJK3MP( saberMoveName_t move, int mode, int power, bool duelOrSiege, int time, int attackWound,
								int idleWound ) {
	if ( time <= attackWound ) {
		return 0.0f;
	}
	if ( SaberAttackContactJK3MP( move ) ) {
		return ( duelOrSiege ? 2.5f : 5.0f ) * power;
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
	return limbs == ARM_RIGHT ? 0.5f : limbs == ARM_LEFT ? 0.65f : 1.0f;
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
									 int idleWound ) {
	if ( time <= attackWound ) {
		return 0;
	}
	if ( !SaberAttackContactJK3MP( move ) ) {
		return time > idleWound ? 1 : 0;
	}
	const int duration	= end - start;
	const int remaining = end - time;
	if ( move == LS_ROLL_STAB ) {
		// CheckSaberDamage applies the generic special ramp after the style's own damage.
		const int base = style == 6 || style == 7 ? AttackDamageJK3MP( duration, remaining, 90, 0.5f )
						 : style == 3			  ? 100
						 : style == 2			  ? 60
												  : 35;
		return AttackDamageJK3MP( duration, remaining, base + 5, 0.5f, 5 );
	}
	if ( style == 6 || style == 7 ) {
		const int damage = AttackDamageJK3MP( duration, remaining, move <= LS_A_T2B ? 70 : 90, 0.5f );
		// The general special-attack branch ramps a second time after the
		// paired style branch. Back attacks explicitly skip that second pass.
		return move == LS_JUMPATTACK_DUAL || ButterflyJK3MP( move )
				   ? AttackDamageJK3MP( duration, remaining, damage + 5, 0.5f )
				   : damage;
	}
	if ( move >= LS_A_BACKSTAB && move <= LS_A_BACK_CR ) {
		return AttackDamageJK3MP( duration, remaining, style == 2 ? 25 : 30, 0.5f );
	}
	if ( move == LS_A_JUMP_T__B_ ) {
		return AttackDamageJK3MP( duration, remaining, 180, 0.65f ) + 5;
	}
	if ( move == LS_A_LUNGE ) {
		return remaining <= duration * 0.4f ? 2 : AttackDamageJK3MP( duration, remaining, 30, 0.3f ) + 2;
	}
	if ( move == LS_A_FLIP_STAB || move == LS_A_FLIP_SLASH ) {
		const int damage = AttackDamageJK3MP( duration, remaining, 80, 0.5f ) + 5;
		return damage <= 40 || remaining <= duration * 0.4f ? 2 : damage;
	}
	if ( style == 3 ) {
		return AttackDamageJK3MP( duration, remaining, 120, 0.5f );
	}
	return style == 2 ? 60 : 35;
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

constexpr void RecordSaberWoundJK3MP( int time, saberContact_t contact, int &idleWound, int &attackWound, int mode ) {
	if ( contact != saberContact_t::MISS ) {
		idleWound	= time + 350;
		if ( contact != saberContact_t::HIT ) {
			attackWound = time;
		} else if ( !mode ) {
			attackWound = time + 100;
		}
	}
}
} // namespace jkx
