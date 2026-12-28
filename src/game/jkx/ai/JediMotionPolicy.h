// Copyright (C) 2026 JKX
#pragma once

#include "../weapon/JK2CombatPolicy.h"

namespace jkx {

enum class jediOpening_t {
	None,
	Flip,
	Wall,
	Backstab
};

// Jedi_CheckEnemyMovement deliberately gives the attacker an opening.
// An ineligible attack must not consume the rank roll.
constexpr bool JediOpeningPossible( jediOpening_t attack, float reach, bool grounded, float front ) {
	switch ( attack ) {
		case jediOpening_t::Flip:
			return true;
		case jediOpening_t::Wall:
			return !grounded && reach < 256.0f;
		case jediOpening_t::Backstab:
			return reach > 64.0f && reach < 256.0f && front <= 0.0f;
		default:
			return false;
	}
}

constexpr bool JediYieldToAttack( jediOpening_t attack, int draw ) {
	return attack == jediOpening_t::Backstab ? draw == 0 : attack != jediOpening_t::None && draw < jk2::RANK_LT;
}

constexpr bool JediOpeningStep( jediOpening_t attack, float distance ) {
	return ( attack == jediOpening_t::Wall && distance > 32.0f ) ||
		   ( attack == jediOpening_t::Backstab && distance > 64.0f );
}

} // namespace jkx
