#pragma once

#include "EffectPolicy.h"

namespace jkx {

constexpr bool EffectFrameDue( int state, int muzzleFlashTime, int nextEffect, int now ) {
	// CG_FX observes the client delay before consuming a changed shot
	// number. State 10 survives the server wrap check but is not a
	// one-shot on the client, so it repeats until the next use.
	return nextEffect <= now && state != FX_STATE_OFF &&
		   ( state >= FX_STATE_ONE_SHOT_LIMIT || state != muzzleFlashTime );
}

} // namespace jkx
