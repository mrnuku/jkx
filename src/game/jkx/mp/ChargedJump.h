#pragma once
#include "../force/ChargedJump.h"

namespace jkx {

constexpr float ChargeJumpStepMP( float charge, int rank ) {
	const float limit = rank == 3 ? 840.0f : rank == 2 ? 590.0f : rank == 1 ? 420.0f : 0.0f;
	const float next  = charge + 225.0f / 64.0f * 50.0f;
	return next > limit ? limit : next;
}

// Both MP releases use +400 for a tap despite testing against +40.
constexpr float ChargedLaunchMP( float charge, float vertical ) {
	return ( vertical < -30.0f ? -30.0f : vertical ) + ( charge < 265.0f ? 625.0f : charge );
}
}
