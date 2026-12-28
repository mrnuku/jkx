// Copyright (C) 2026 JKX
#pragma once
#include "../../mp/GameTypeIds.h"

namespace jkx {
constexpr int SIEGE_ROUND_BEGIN_TIME = 5000;

// An admitted player waiting in the spectator camera has a desired team.
// Voluntary observers may retain a team in userinfo, but never count.
constexpr int SiegeDesiredTeamJK3MP( bool admitted, bool watching, int accepted ) {
	return admitted && !watching && ( accepted == TEAM_MARINE || accepted == TEAM_STROGG ) ? accepted : TEAM_NONE;
}

constexpr bool SiegeTeamsReadyJK3MP( int first, int second ) {
	return first > 0 && second > 0;
}
}
