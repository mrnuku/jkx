// Copyright (C) 2026 JKX
#pragma once

class idPlayer;

namespace jkx {
enum class botTeamState_t {
	none,
	following,
	assisting,
	regroup
};

constexpr bool BotLeaderEligibleMP( bool sameTeam, bool teamplay, bool attachment ) {
	return sameTeam || ( !teamplay && attachment );
}

constexpr bool BotNeedsHelpMP( int health, int worst ) {
	return health < 50 && health < worst;
}

constexpr botTeamState_t BotSquadOrderMP( botTeamState_t current, bool needsHelp, bool helped ) {
	if ( needsHelp && !helped ) {
		return botTeamState_t::assisting;
	}
	return current == botTeamState_t::assisting ? botTeamState_t::following : current;
}

constexpr bool BotRegroupMP( int now, int interval, int roll ) {
	return interval < now && roll < 5;
}

idPlayer *BotFollowLeaderMP( const idPlayer &self );
}
