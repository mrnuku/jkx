// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// codemp/game/g_bot.c polls the total population, including spectators.
constexpr int BOT_POPULATION_INTERVAL_JK3 = 10000;

constexpr bool CheckMinimumPlayersJK3( int now, int deadline, bool intermission, bool siege = false ) {
	return !siege && !intermission && now >= BOT_POPULATION_INTERVAL_JK3 && now >= deadline;
}

// G_RemoveRandomBot walks client slots in order, first looking for a free spectator.
constexpr int RemovalCandidateJK3( int selected, int slot, bool spectating, bool following ) {
	if ( spectating && following ) {
		return selected;
	}
	if ( spectating || selected < 0 ) {
		return slot;
	}
	return selected;
}
}
