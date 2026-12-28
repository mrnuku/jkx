// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"
#include "PowerDuel.h"

namespace jkx {
enum class exitReasonJK3MP_t {
	Other,
	Time,
	Red,
	Blue,
	DuelWins,
	Kills
};

// CheckExitRules diagnoses the ordinary limits, including a one-frag
// duel with its public kill notice suppressed. Neither a capture nor
// the active g_endPDuel path prints the old Power Duel breakdown.
constexpr const char *ExitDiagnosticJK3MP( gameVariant_t variant, bool enabled, exitReasonJK3MP_t reason ) {
	if ( variant != gameVariant_t::JK3MP || !enabled ) {
		return nullptr;
	}
	switch ( reason ) {
		case exitReasonJK3MP_t::Time:
			return "Timelimit hit (1)";
		case exitReasonJK3MP_t::Red:
			return "Kill limit (1)";
		case exitReasonJK3MP_t::Blue:
			return "Kill limit (2)";
		case exitReasonJK3MP_t::DuelWins:
			return "Duel limit hit (1)";
		case exitReasonJK3MP_t::Kills:
			return "Kill limit (3)";
		default:
			return nullptr;
	}
}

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
