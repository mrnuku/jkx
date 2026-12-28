// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// AddTournamentPlayer skips lagging spectators without stripping their place
// in line. AddPowerDuelPlayers has its own admission rules.
constexpr bool DuelPingAllowedJK3MP( bool allowHighPing, int ping ) {
	return allowHighPing || ping < 999;
}

// CheckVote treats Duel and Power Duel as a single family. The release
// adjusts only fraglimit. OpenJK also clears timelimit on entry.
constexpr int DuelVoteLimitJK3MP( bool enabled, bool fromDuel, bool toDuel, int limit ) {
	if ( !enabled || fromDuel == toDuel ) {
		return limit;
	}
	if ( toDuel ) {
		return limit == 0 || limit > 3 ? 3 : limit;
	}
	return limit != 0 && limit < 20 ? 20 : limit;
}
} // namespace jkx
