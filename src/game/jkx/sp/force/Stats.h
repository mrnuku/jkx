// Copyright (C) 2026 JKX
#pragma once

#include "../../GameVariant.h"

class idActor;

namespace jkx {

// Only Academy's PM_CheckJump also credits the start of a long leap
// and the first ascent past normal jump height. Wall moves just drain.
constexpr bool CountsForceUseSP( gameTitle_t campaign, bool localPlayer, bool movementJump ) {
	return localPlayer && ( campaign == GAME_JK3 || ( campaign == GAME_JK2 && !movementJump ) );
}

void RecordPower( idActor &actor, const char *name, bool movementJump = false );

} // namespace jkx
