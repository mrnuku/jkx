#pragma once
#include "../mp/ForceRegen.h"

namespace jkx {
// Outcast grants at most one pulse and restarts the delay from this command.
constexpr int RegenerateForceJK2MP( int now, int interval, bool blocked, bool boon, int &deadline, int &energy ) {
	if ( blocked || energy >= 100 || now <= deadline ) {
		return 0;
	}
	deadline = now + interval;
	return ForcePowerRegenerate( 1, boon, energy );
}
}
