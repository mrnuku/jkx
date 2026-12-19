#pragma once

#include "../GameVariant.h"

namespace jkx {
// PM_CrashLandEffect evaluates the previous vertical speed, before Force,
// duck and roll modifiers, independently of damage and the footstep event.
constexpr bool CrashLandEffect( gameTitle_t title, bool wet, float previousVelocity ) {
	return title == GAME_JK3 && !wet && ( previousVelocity <= -300.0f || previousVelocity >= 300.0f );
}
}
