// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Jedi_Attack requires BOTH_RUN_DUAL before the nested flip test. An
// existing flip therefore never consumes a second roll for a chained flip.
constexpr bool AloraApproachJK3( bool dualRun, bool ready, int forward, int right, bool walking, bool attacking,
								 float distanceSquared ) {
	return dualRun && ready && forward > 0 && right > -32 && right < 32 && !walking && !attacking &&
		   distanceSquared > 80.0f * 80.0f;
}

constexpr bool AloraSpinThrowJK3( int style, bool inFlight, float distanceSquared ) {
	return style == 6 && !inFlight && distanceSquared >= 120.0f * 120.0f;
}
}
