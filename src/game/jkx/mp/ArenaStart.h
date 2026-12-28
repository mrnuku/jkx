// Copyright (C) 2026 JKX
#pragma once
#include "Spectator.h"

namespace jkx {
// SpotWouldTelefrag tests the unraised map point, regardless of the
// joining player's previous stance. Q4 places players by their feet.
constexpr float arenaHalfWidthMP = 15.0f;
constexpr float arenaBottomMP	 = -24.0f;
constexpr float arenaTopMP		 = 40.0f;
constexpr float arenaSpawnFeetMP = arenaBottomMP + 9.0f;

constexpr bool SpawnBlockerMP( bool academy, bool self, bool player, bool npc ) {
	return !self && ( player || ( academy && npc ) );
}

constexpr bool SagaFallbackMP( bool saga, bool imperial, bool rebel ) {
	return !saga || ( !imperial && !rebel );
}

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
