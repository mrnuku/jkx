#pragma once
#include "Spectator.h"

namespace jkx {
constexpr bool InitialStartMP( bool local, bool bot, bool used, bool academyDuel, bool teamPool ) {
	return local && !bot && !used && !academyDuel && !teamPool;
}

// ClientSpawn rerolls excluded participants *after* distance selection.
// Keep the same eligible subset without looping on malformed maps whose
// entire far half is forbidden. Only then widen to the remaining starts.
constexpr int ArenaRetryCount( int allowedFar, int allowedTotal ) {
	return allowedFar ? allowedFar : allowedTotal;
}

// Raven counts ideal class matches but indexes spots, not classSpots.
constexpr int SiegeStartCount( int available, int matches ) {
	return matches ? matches : available;
}
}
