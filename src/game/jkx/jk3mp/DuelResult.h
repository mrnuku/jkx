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

// G_AddPowerDuelScore skips the first fallen partner even if the surviving
// partner wins. G_AddPowerDuelLoserScore includes that partner on defeat.
constexpr int PowerDuelResultJK3MP( bool winningSide, bool eliminated, bool spectator, int health ) {
	if ( winningSide ) {
		return PowerDuelActive( true, spectator, health, eliminated ) ? 1 : 0;
	}
	return eliminated || ( !spectator && health <= 0 ) ? -1 : 0;
}
}
