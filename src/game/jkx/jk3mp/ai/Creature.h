// Copyright (C) 2026 JKX
#pragma once

#include "../../ai/HowlerPolicy.h"
#include "../../ai/MineMonsterPolicy.h"

namespace jkx {

// Class pain is installed independently of the enemy-only behavior set.
// The arena Howler retains the Outcast threshold even on Academy maps.
constexpr int CreaturePainJK3MP( bool mine, int damage ) {
	return mine ? MinePainDuration( damage ) : HowlerInterrupt( false, false, damage ) ? HOWLER_PAIN_HOLD : 0;
}

constexpr bool CreatureNoticesJK3MP( bool mine, float distanceSquared ) {
	return mine ? MineSensePlayer( distanceSquared ) : HowlerNoticesPlayer( distanceSquared );
}

constexpr bool CreatureIdleHoldsGoalJK3MP( bool mine, bool look, bool enemy ) {
	return !mine && !look && !enemy;
}

enum class creatureActionMP_t {
	Hunt,
	Advance,
	Bite
};

constexpr creatureActionMP_t CreatureActionJK3MP( bool mine, bool visible, bool goal, float distanceSq, bool waiting,
												  bool attackDone ) {
	// Both combat routines check LOS and pending navigation before even
	// servicing a delayed bite. Preserve the timers while pursuing.
	if ( !visible || goal ) {
		return creatureActionMP_t::Hunt;
	}
	const bool advance = mine ? MineAdvance( distanceSq, waiting, attackDone )
							  : !HowlerBite( visible, goal, distanceSq, waiting, attackDone );
	return advance ? creatureActionMP_t::Advance : creatureActionMP_t::Bite;
}

template<class Draw> constexpr mineAttack_t CreatureStrikeJK3MP( bool mine, float height, Draw &draw ) {
	if ( mine ) {
		return MineAttack( height, draw );
	}
	return { "BOTH_ATTACK1", HowlerRecovery( draw( ) ), HOWLER_BITE_DELAY, 5 };
}

} // namespace jkx
