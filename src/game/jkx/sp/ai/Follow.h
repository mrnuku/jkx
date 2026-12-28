// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Q3_SetNavGoal installs both kinds of destination. Academy's Q3_Set
// registers a new movement task only for a TAG, not a named entity.
constexpr bool WaitForNavGoalSP( bool academy, bool marker ) {
	return !academy || marker;
}

// Outcast completes even after a short landing. Academy's NPC_BSJump
// returns to facing while UpdateGoal still has a pending movement task.
constexpr bool RetryJumpSP( bool academy, bool pending, bool reached ) {
	return academy && pending && !reached;
}

} // namespace jkx
