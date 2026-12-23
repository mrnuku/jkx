#pragma once

#include "../GameVariant.h"
#include "PowerDuel.h"

namespace jkx {
constexpr bool DuelWinLimitReached( int wins, int limit ) {
	return limit > 0 && wins >= limit;
}

// AdjustTournamentScores and RemoveDuelDrawLoser both retain the first ranked
// contestant when even health plus armor is tied. SortRanks starts in slot order.
constexpr int DuelLoserJK3MP( int first, int second, int firstScore, int secondScore, int firstVitality,
							  int secondVitality, int forfeit ) {
	if ( first < 0 || second < 0 || first == second ) {
		return -1;
	}
	if ( forfeit != -1 ) {
		return forfeit == first || forfeit == second ? forfeit : -1;
	}
	if ( firstScore != secondScore ) {
		return firstScore < secondScore ? first : second;
	}
	if ( firstVitality != secondVitality ) {
		return firstVitality < secondVitality ? first : second;
	}
	return first < second ? second : first;
}

// Outcast awards a win only when the second ranked player leaves. Academy
// awards it for either departure and clears the survivor's round score.
constexpr bool DuelDisconnectWinMP( gameVariant_t variant, int leaving, int remaining, int leavingScore,
									int remainingScore ) {
	if ( leaving < 0 || remaining < 0 || leaving == remaining ) {
		return false;
	}
	return variant == gameVariant_t::JK3MP ||
		   ( variant == gameVariant_t::JK2MP &&
			 DuelLoserJK3MP( leaving, remaining, leavingScore, remainingScore, 0, 0, -1 ) == leaving );
}

// G_AddPowerDuelScore skips the first fallen partner even if the surviving
// partner wins. G_AddPowerDuelLoserScore includes that partner on defeat.
constexpr int PowerDuelResultJK3MP( bool winningSide, bool eliminated, bool spectator, int health ) {
	if ( winningSide ) {
		return PowerDuelActive( true, spectator, health, eliminated ) ? 1 : 0;
	}
	return eliminated || ( !spectator && health <= 0 ) ? -1 : 0;
}
}
