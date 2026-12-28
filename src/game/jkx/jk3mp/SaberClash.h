// Copyright (C) 2026 JKX
#pragma once
#include "SaberContact.h"

namespace jkx {
// CheckSaberDamage uses a separate question for the blade that was hit.
// Even outside their wound windows these attacks defend at level one.
constexpr int SaberDefensePowerJK3MP( saberMoveName_t move, int posePower ) {
	switch ( move ) {
		case LS_A_BACKSTAB:
		case LS_A_LUNGE:
		case LS_PULL_ATTACK_STAB:
		case LS_DUAL_FB:
		case LS_DUAL_LR:
		case LS_ROLL_STAB:
			return 1;
		default:
			return posePower;
	}
}

constexpr int SaberKataBonusJK3MP( saberMoveName_t move ) {
	return move >= LS_A1_SPECIAL && move <= LS_A3_SPECIAL ? 1 : 0;
}

// G_SaberAttackPower compensates for the faster travel of light stances.
// This affects deflection eligibility, never the damage of a body hit.
constexpr int SaberAttackPowerJK3MP( int style, bool attacking, int distance, bool broken ) {
	const int base		= style == 6 || style == 7 ? 2 : style;
	const int tolerance = style == 1 ? 24 : style == 3 ? 8 : 16;
	const int power		= attacking ? 2 * base + 1 + ( distance + tolerance - 1 ) / tolerance : base;
	const int value		= broken ? power * 3 / 10 : power;
	return value < 1 ? 1 : value > 16 ? 16 : value;
}

enum class saberClashJK3MP_t {
	BREAK_DEFENDER,
	BOUNCE_DEFENDER,
	BREAK_ATTACKER
};

constexpr saberClashJK3MP_t SaberAdvantageJK3MP( int attack, int defense ) {
	// Raven compares the loser's advantage with +1. A tie therefore
	// breaks the attacker before the symmetric bounce case can run.
	return attack > defense + 1 ? saberClashJK3MP_t::BREAK_DEFENDER
		   : attack > defense	? saberClashJK3MP_t::BOUNCE_DEFENDER
								: saberClashJK3MP_t::BREAK_ATTACKER;
}

constexpr bool WallBounceJK3( saberMoveName_t move, bool enabled ) {
	return enabled && ( ( move >= LS_A_TL2BR && move <= LS_A_T2B ) || move == LS_A_JUMP_T__B_ );
}

// WP_GetSaberDeflectionAngle compares the original quadrants before
// mirroring the defender. Only the outgoing deflection uses the mirror.
constexpr int GuardDistanceJK3MP( int start, int guard ) {
	const int distance = start > guard ? start - guard : guard - start;
	return distance > 4 ? 8 - distance : distance;
}

constexpr int MirrorGuardJK3MP( int guard ) {
	return guard == SABER_B ? SABER_B : SABER_BL - guard;
}

constexpr int RedirectQuadJK3MP( int end, int mirror ) {
	const int diff = mirror - end;
	// Raven's negative wrap adds four to -4 + diff, leaving diff unchanged.
	const int delta	 = diff > 4 ? 8 - diff : diff;
	const int result = end + ( delta + ( delta > 0 ? 1 : 0 ) ) / 2;
	return result < SABER_BR ? SABER_B + result : result;
}

constexpr bool DeflectionFreshJK3MP( int age, int opposingAge ) {
	return age >= 0 && age <= 500 && opposingAge >= 0 && opposingAge <= 500;
}

constexpr bool CrushGuardJK3MP( int attack, int defense, int strength, bool special, int roll ) {
	return ( attack > 2 || special ) &&
		   ( defense < attack || ( defense == attack && ( 2 * roll >= strength * 3 || special ) ) );
}

template<class Draw> constexpr bool DisarmRollJK3MP( int own, int other, Draw draw ) {
	// A two-level advantage still gets the second roll if the first fails.
	return ( other > own + 1 && draw( 10 ) < 7 ) || ( other > own && draw( 10 ) < 3 );
}

} // namespace jkx
