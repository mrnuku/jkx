// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Raven's ForceThrow indexes forcePowerNeeded by the attacker's rank
// here, even though casting itself always looks up the power.
constexpr int ThrowAbsorbCostJK3( int rank ) {
	return rank == 1 ? 10 : rank == 2 ? 50 : rank == 3 ? 15 : 0;
}

constexpr bool AbsorbCountersThrowJK3( int absorb, float facing, bool noResist = false ) {
	return absorb > 0 && !noResist && facing > 0.3f;
}

// Facing away still reduces the shove. Even full absorption leaves a
// tenth of the impulse when the defender can't counter the throw.
constexpr float AbsorbedThrowStrengthJK3( float strength, int rank, int absorb ) {
	return !absorb ? strength : strength / ( rank <= absorb ? 10.0f : rank - absorb == 1 ? 6.0f : 2.0f );
}

constexpr bool BusyResistingThrowJK3( int now, int rageRecovery, bool drainGrab ) {
	return now <= rageRecovery || drainGrab;
}
}
