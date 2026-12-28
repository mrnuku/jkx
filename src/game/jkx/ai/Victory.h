// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// player_die checks the attacker before scoring suicides and team kills.
// Arena scripts require a client (including an NPC) on the attacker.
constexpr bool VictoryOwner( bool arena, bool academy, bool client ) {
	return !arena || ( academy && client );
}

constexpr bool VictoryCommander( int rank, int commanderRank, int draw ) {
	return commanderRank > rank && draw == 0;
}

constexpr bool VictoryReady( int deadline, int now ) {
	return deadline != 0 && deadline < now;
}
}
