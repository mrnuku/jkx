#pragma once

#include "../../../mp/GameTypeIds.h"
#include "../../hud/MenuCondition.h"

namespace jkx {
enum class pausePopup_t {
	CLOSED,
	ABOUT,
	JOIN,
	VOTE,
	CALL_VOTE
};

int JoinModeMP( );

// Converted menu data can select a native request, never add console text.
constexpr const char *JoinRequestMP( const char *action, bool academy ) {
	const char *requests[] = { "team free", "team red", "team blue", "team s" };
	for ( const char *request : requests ) {
		if ( MenuEqual( action, request ) ) {
			return request;
		}
	}
	if ( academy && MenuEqual( action, "duelteam single" ) ) {
		return "duelteam single";
	}
	return academy && MenuEqual( action, "duelteam double" ) ? "duelteam double" : nullptr;
}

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
