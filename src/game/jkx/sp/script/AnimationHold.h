// Copyright (C) 2026 JKX
#pragma once

#include "../../script/AnimationHold.h"

namespace jkx {
struct animationTasksSP_t {
	int serial;
	int upper;
	int lower;

	constexpr void AssignSP( animationHold_t hold, bool torso, bool legs, bool replaceBoth ) {
		// NPC_SetAnim restarts a clip by zeroing its timer first. This releases
		// just that half of BOTH. A nonzero SET_ANIM_HOLDTIME instead replaces
		// the pending ID directly, so Q3_TaskIDComplete clears every alias.
		do {
			serial = serial == 0x7fffffff ? 1 : serial + 1;
		} while ( serial == upper || serial == lower );
		if ( replaceBoth && upper == lower ) {
			upper = lower = 0;
		}
		upper = hold.upper ? ( torso ? serial : upper ) : 0;
		lower = hold.lower ? ( legs ? serial : lower ) : 0;
	}
};

// Academy NPC_SetAnim strips only the protected part of a request. Another
// locked move can advance the sequence and death can interrupt it.
constexpr bool CanReplaceLockedAnimation( bool alive, bool timed, bool locked, bool nextLocked ) {
	return !alive || !timed || !locked || nextLocked;
}
} // namespace jkx
