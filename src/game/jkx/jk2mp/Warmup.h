// Copyright (C) 2026 JKX
#pragma once

#include "../../mp/GameTypeIds.h"

namespace jkx {
// Outcast SP_worldspawn samples g_doWarmup once. CheckTournament
// explicitly bypasses duel. Academy's release disables the worldspawn
// branch and clears warmup in CalculateRanks. OpenJK later reinstates it.
constexpr bool WarmupJK2MP( gameType_t mode, bool enabled, int seconds ) {
	return enabled && seconds > 0 && ( mode == GAME_DM || mode == GAME_TDM || mode == GAME_CTF );
}

// CheckTournament counts two active players through GT_TEAM. Only
// objective games need one player per side. Losing the roster cancels
// the timer, and editing g_warmup starts a fresh interval.
constexpr bool WaitForWarmupJK2MP( int now, int seconds, bool changed, bool flags, int players, int red, int blue,
								   int &deadline ) {
	if ( seconds <= 0 ) {
		deadline = 0;
		return false;
	}
	if ( flags ? red < 1 || blue < 1 : players < 2 ) {
		deadline = 0;
		return true;
	}
	if ( !deadline || changed ) {
		// CG_DrawWarmup includes the current second in its displayed count.
		const long long end = now + ( seconds - 1LL ) * 1000;
		deadline			= end > 0x7fffffff ? 0x7fffffff : int( end );
		return true;
	}
	return now <= deadline;
}

constexpr int WarmupSecondsJK2MP( int now, int deadline ) {
	return deadline > 0 && deadline >= now ? ( deadline - now ) / 1000 + 1 : 0;
}
} // namespace jkx
