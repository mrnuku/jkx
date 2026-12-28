// Copyright (C) 2026 JKX
#pragma once

#include "../../GameVariant.h"

namespace jkx {

// A live reservation has two matching spawn IDs. Slot reuse, death, and
// interrupted handoffs must not leave the marker unavailable to the squad.
constexpr bool AvailableCombatPointSP( int actor, int point, int owner, int claimed, bool alive, bool hidden ) {
	return owner == 0 || owner == actor || claimed != point || !alive || hidden;
}

constexpr bool OwnsCombatPointSP( int actor, int point, int owner, int claimed ) {
	return point != 0 && actor != 0 && actor == owner && point == claimed;
}

constexpr bool CanTransferPointSP( gameTitle_t title, bool multiplayer, bool blocked, bool scriptedMove ) {
	// Academy retains ST_TransferMoveGoal but neither ST_Move nor the
	// commander calls it. Outcast keeps the scripted mover on its own task.
	return title == GAME_JK2 && !multiplayer && blocked && !scriptedMove;
}

} // namespace jkx
