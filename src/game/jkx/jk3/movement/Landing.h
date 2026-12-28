// Copyright (C) 2026 JKX
#pragma once

#include "../../GameVariant.h"

namespace jkx {
constexpr bool FootstepEffect( int level, bool terrain ) {
	return level >= 2 && terrain;
}

constexpr bool FootstepMark( int level, bool soft ) {
	// CG_PlayerFootsteps uses level four to inspect decals even on rock.
	return level >= 4 || ( level >= 3 && soft );
}

// PM_CrashLandEffect evaluates the previous vertical speed, before Force,
// duck and roll modifiers, independently of damage and the footstep event.
constexpr bool CrashLandEffect( gameTitle_t title, bool wet, float previousVelocity ) {
	return title == GAME_JK3 && !wet && ( previousVelocity <= -300.0f || previousVelocity >= 300.0f );
}
}
