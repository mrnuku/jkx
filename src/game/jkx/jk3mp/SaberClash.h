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
} // namespace jkx
