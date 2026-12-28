// Copyright (C) 2026 JKX
#pragma once

#include "EffectPolicy.h"

namespace jkx {

constexpr float EffectTraceDistance( bool multiplayer ) {
	// FX_MAX_TRACE_DIST is the full signed world span in both campaigns.
	// The arena clients use the shorter FX scheduler limit.
	return multiplayer ? 16384.0f : 131072.0f;
}

struct effectSide_t {
	float x;
	float y;
	float z;
};

constexpr effectSide_t EffectSide( float x, float y, float z, bool multiplayer ) {
	// Raven's MakeNormalVectors rotates the forward vector before
	// projecting it onto the perpendicular plane. Campaign EV_PLAY_EFFECT
	// recomputes up as forward x side. MP's CFxScheduler keeps side x
	// forward instead, so convert right to Q4 left for its rotation matrix.
	return multiplayer ? effectSide_t{ -z, x, -y } : effectSide_t{ z, -x, y };
}

constexpr bool EffectFrameDue( int state, int muzzleFlashTime, int nextEffect, int now ) {
	// CG_FX observes the client delay before consuming a changed shot
	// number. State 10 survives the server wrap check but is not a
	// one-shot on the client, so it repeats until the next use.
	return nextEffect <= now && state != FX_STATE_OFF &&
		   ( state >= FX_STATE_ONE_SHOT_LIMIT || state != muzzleFlashTime );
}

} // namespace jkx
