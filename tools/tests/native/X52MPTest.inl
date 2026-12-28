// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/Creature.h"
#include "src/game/jkx/ai/ProbeFlight.h"

namespace {

constexpr bool CreaturePursuitX52( bool mine ) {
	using action_t = jkx::creatureActionMP_t;
	return jkx::CreatureNoticesJK3MP( mine, 256 * 256 - 1 ) && !jkx::CreatureNoticesJK3MP( mine, 256 * 256 ) &&
		   jkx::CreatureActionJK3MP( mine, true, false, 54 * 54, false, true ) == action_t::Bite &&
		   jkx::CreatureActionJK3MP( mine, true, false, 54 * 54 + 1, false, true ) == action_t::Advance &&
		   jkx::CreatureActionJK3MP( mine, true, false, 0, true, true ) == action_t::Advance &&
		   jkx::CreatureActionJK3MP( mine, true, false, 128 * 128, false, false ) == action_t::Bite &&
		   jkx::CreatureActionJK3MP( mine, false, false, 0, false, false ) == action_t::Hunt &&
		   jkx::CreatureActionJK3MP( mine, true, true, 0, false, false ) == action_t::Hunt;
}

static_assert( jkx::CreatureIdleHoldsGoalJK3MP( false, false, false ) );
static_assert( !jkx::CreatureIdleHoldsGoalJK3MP( true, false, false ) );
static_assert( !jkx::CreatureIdleHoldsGoalJK3MP( false, true, false ) );
static_assert( !jkx::CreatureIdleHoldsGoalJK3MP( false, false, true ) );
static_assert( CreaturePursuitX52( true ) && CreaturePursuitX52( false ) );
static_assert( jkx::IsProbeOrder( "bs_stand_guard" ) && !jkx::IsProbeOrder( "bs_sleep" ) );

} // namespace
