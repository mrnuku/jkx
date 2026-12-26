#pragma once

#include "../../script/AnimationHold.h"

namespace jkx {
// Academy NPC_SetAnim strips only the protected part of a request. Another
// locked move can advance the sequence and death can interrupt it.
constexpr bool CanReplaceLockedAnimation( bool alive, bool timed, bool locked, bool nextLocked ) {
	return !alive || !timed || !locked || nextLocked;
}
} // namespace jkx
