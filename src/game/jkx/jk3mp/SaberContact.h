#pragma once
#include "../jk2mp/SaberContact.h"
#include "Arm.h"

namespace jkx {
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
constexpr int AttackDamageJK3MP( int duration, int remaining, int maximum, float peak ) {
	if ( duration <= 0 ) {
		return 2;
	}
	const float point  = remaining / ( duration * ( 1.0f - peak ) );
	const int	damage = int( maximum * ( point > 1.0f ? 2.0f - point : point ) );
	return damage < 2 ? 2 : damage;
}

constexpr int SaberTraceDamageJK3MP( saberMoveName_t move, int style, int time, int start, int end, int attackWound,
									 int idleWound ) {
	if ( time <= attackWound ) {
		return 0;
	}
	if ( ( move < LS_A_TL2BR || move > LS_A_FLIP_SLASH ) && !( style == 6 && move == LS_JUMPATTACK_DUAL ) ) {
		return time > idleWound ? 1 : 0;
	}
	const int duration	= end - start;
	const int remaining = end - time;
	if ( style == 6 || style == 7 ) {
		return AttackDamageJK3MP( duration, remaining, move <= LS_A_T2B ? 70 : 90, 0.5f );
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

constexpr int SaberBodyDamageJK3MP( saberMoveName_t move, int damage, bool wieldingSaber ) {
	if ( !wieldingSaber || damage <= 1 || move > LS_A_T2B ) {
		return damage;
	}
	return damage == 35 ? 24 : damage / 2;
}

constexpr void RecordSaberWoundJK3MP( int time, saberContact_t contact, int &idleWound, int &attackWound ) {
	if ( contact != saberContact_t::MISS ) {
		idleWound	= time + 350;
		attackWound = contact == saberContact_t::HIT ? time + 100 : time;
	}
}
} // namespace jkx
