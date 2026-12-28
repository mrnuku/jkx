// Copyright (C) 2026 JKX
#pragma once
#include "../mp/ForceRegen.h"

namespace jkx {
// Outcast grants at most one pulse and restarts the delay from this command.
constexpr int RegenerateForceJK2MP( int now, int interval, bool blocked, bool boon, int &deadline, int &energy,
									int pulse = 1 ) {
	// At capacity the pulse still consumes the deadline. Spending just
	// after it must wait the same interval as any other expenditure.
	if ( blocked || now <= deadline ) {
		return 0;
	}
	deadline = now + interval;
	return ForcePowerRegenerate( 1, boon, energy, pulse );
}
}
