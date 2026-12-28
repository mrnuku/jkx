// Copyright (C) 2026 JKX
#pragma once

#include "../../GameVariant.h"

namespace jkx {

constexpr bool CanTransferPointJK2SP( gameTitle_t title, bool multiplayer, bool blocked, bool scriptedMove ) {
	// Academy retains ST_TransferMoveGoal but neither ST_Move nor the
	// commander calls it. Outcast keeps the scripted mover on its own task.
	return title == GAME_JK2 && !multiplayer && blocked && !scriptedMove;
}

} // namespace jkx
