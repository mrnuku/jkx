// Copyright (C) 2026 JKX
#pragma once

#include "../../ai/ProbeFlight.h"

namespace jkx {
// Both codemp hunters take a navigation direction, not a second full
// NPC_MoveToGoal command. The probe alone requires range for a blind step.
constexpr bool AirborneRouteJK3MP( bool remote, bool visible, float horizontalSquared ) {
	return !visible && ( remote || ProbeAdvances( horizontalSquared ) );
}

constexpr float AirborneRouteHeightJK3MP( float velocity, float step, bool combat ) {
	return !combat && step != 0 ? ProbeRouteHeight( step ) : velocity;
}
}
