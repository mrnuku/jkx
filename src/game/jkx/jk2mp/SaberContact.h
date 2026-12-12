#pragma once

namespace jkx {
// Raven JK2MP WP_SabersCheckLock. A normal free-for-all has no paired contests.
constexpr bool SaberLockMode( bool tournament, bool mutualDuel ) {
	return tournament || mutualDuel;
}

// The SP broken-guard and knockaway finishers drop a loose hilt.
// JK2MP keeps the saber equipped, even on a broken parry.
constexpr bool CanDropHeldSaber( bool multiplayer ) {
	return !multiplayer;
}
}
