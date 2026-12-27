#pragma once

#include "../../../mp/GameTypeIds.h"

namespace jkx {
enum class pausePopup_t {
	CLOSED,
	ABOUT,
	VOTE,
	CALL_VOTE
};

// The PC cvarFloatList values are sparse. Siege and Saga ride the team
// transport, but each has a different caption and score-limit mask.
constexpr int AboutGameTypeMP( gameType_t type, bool academy, bool objective, bool powerDuel, bool holocron,
							   bool master, bool capture = false ) {
	switch ( type ) {
		case GAME_DM:
			return holocron ? 1 : master ? 2 : 0;
		case GAME_DUEL:
		case GAME_TOURNEY:
			return academy && powerDuel ? 4 : 3;
		case GAME_TDM:
			return ( academy ? 6 : 5 ) + int( objective );
		case GAME_CTF:
			return academy || capture ? 8 : 7;
		default:
			return -1;
	}
}

constexpr int BallotRowMP( int focus, int step ) {
	if ( focus < 0 || focus > 1 ) {
		return step < 0 ? 1 : step > 0 ? 0 : -1;
	}
	return step ? 1 - focus : focus;
}
}
