#pragma once

namespace jkx {
// Both ClientThink_real implementations ignore PM_Use's event. The
// authoritative command repeats only after the previous deadline, even
// if the previous TryUse trace missed.
constexpr bool UseReadyMP( int now, int useDelay, bool held ) {
	return held && useDelay < now;
}

constexpr bool ValidUseTargetMP( bool academy, bool usable, bool inactive, bool siege, int alliedTeam, int side,
								 bool friendlyObjectives ) {
	return usable &&
		   ( !academy || ( !inactive && ( !siege || !alliedTeam || alliedTeam != side || friendlyObjectives ) ) );
}
} // namespace jkx
