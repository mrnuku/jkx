// Copyright (C) 2026 JKX
#pragma once
#include "../force/ChargedJump.h"

namespace jkx {

constexpr float ChargeLimitMP( int rank ) {
	return rank == 3 ? 840.0f : rank == 2 ? 590.0f : rank == 1 ? 420.0f : 0.0f;
}

constexpr float ChargeJumpStepMP( float charge, int rank ) {
	const float limit = ChargeLimitMP( rank );
	const float next  = charge + 225.0f / 64.0f * 50.0f;
	return next > limit ? limit : next;
}

constexpr bool JumpCueActiveMP( float charge, int rank, int power ) {
	return charge > 0.0f && charge < ChargeLimitMP( rank ) && power >= 10;
}

// Both MP releases use +400 for a tap despite testing against +40.
constexpr float ChargedLaunchMP( float charge, float vertical ) {
	return ( vertical < -30.0f ? -30.0f : vertical ) + ( charge < 265.0f ? 625.0f : charge );
}
}
