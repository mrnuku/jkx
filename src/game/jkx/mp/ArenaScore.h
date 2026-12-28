// Copyright (C) 2026 JKX
#pragma once
#include "../GameVariant.h"

namespace jkx {
// Both player_die paths award the other duelist the point for a suicide
// or world death. A lone player still takes the ordinary penalty.
constexpr int DuelDeathCreditMP( int victim, int first, int second ) {
	if ( victim < 0 || first == second ) {
		return -1;
	}
	return victim == first ? second : victim == second ? first : -1;
}

constexpr bool ChargeTeamExitMP( gameVariant_t variant, bool teamDeathmatch, bool living ) {
	// Academy wraps the team-change suicide in g_dontPenalizeTeam.
	return variant == gameVariant_t::JK2MP && teamDeathmatch && living;
}

constexpr bool CountTeamFragMP( bool teamDeathmatch, bool siege ) {
	return teamDeathmatch && !siege;
}
}
