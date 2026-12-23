#pragma once
#include "../GameVariant.h"

namespace jkx {
enum class teamRequestMP_t {
	AUTO,
	RED,
	BLUE,
	SPECTATOR,
	FOLLOW1,
	FOLLOW2,
	SCOREBOARD,
	COUNT
};

constexpr bool ValidTeamRequestMP( int request ) {
	return request >= 0 && request < int( teamRequestMP_t::COUNT );
}

// PickTeam breaks size ties by team score, with blue winning an exact tie.
constexpr bool PickBlueMP( int red, int blue, int redScore, int blueScore ) {
	return red == blue ? blueScore <= redScore : blue < red;
}

constexpr bool TeamPermittedMP( gameVariant_t variant, int now, int switchTime, bool duel, bool active,
								bool powerDuel ) {
	// Academy's release disables the switch clock and leaves Power Duel
	// membership to the role queue. OpenJK enables the clock again.
	if ( variant == gameVariant_t::JK3MP ) {
		return !powerDuel && !( duel && active );
	}
	return variant == gameVariant_t::JK2MP && now >= switchTime;
}

constexpr bool TeamTooLargeMP( gameVariant_t variant, bool forceBalance, bool trueJedi, int requested, int other ) {
	// SetTeam allows a spread of two after adding the applicant.
	return forceBalance && !( variant == gameVariant_t::JK3MP && trueJedi ) && requested - other > 1;
}

constexpr int FollowRankMP( teamRequestMP_t request ) {
	return request == teamRequestMP_t::FOLLOW1 ? 1 : request == teamRequestMP_t::FOLLOW2 ? 2 : 0;
}
}
