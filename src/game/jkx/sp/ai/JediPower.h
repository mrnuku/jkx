// Copyright (C) 2026 JKX
#pragma once

#include "../../ai/JediTactics.h"

namespace jkx {

// Outcast's mid-range chooser asks only whether the pool covers the cost.
// Academy checks knowledge and restrictions before rolling for a hand power.
// Activation still checks the learned level and action-specific minimum.
constexpr bool JediPowerCandidateSP( bool academy, int energy, int cost, int level, bool blocked ) {
	return energy >= cost && ( !academy || ( level > 0 && !blocked ) );
}

constexpr bool JediThrowOptionSP( bool academy, bool handChoice, int rank, bool usable ) {
	return handChoice ? usable : rank >= jk2::RANK_LT_JG || ( academy && usable );
}

constexpr bool JediRushGripSP( bool grounded, bool canAdvance, float reach, bool dontFire ) {
	return grounded && canAdvance && ( reach > 200.0f || !dontFire );
}

constexpr bool JediCanDrainCloseJK3( int health, int maximum, bool dontFire, int level, int reserve ) {
	return ( dontFire || health * 4 < maximum * 3 ) && level > 0 && reserve >= 20;
}

constexpr bool JediSuppressAttackSP( bool dontFire, bool wet, bool healing, int healRank ) {
	return dontFire || wet || ( healing && healRank < 3 );
}

} // namespace jkx
