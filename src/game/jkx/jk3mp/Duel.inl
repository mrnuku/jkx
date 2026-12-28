// Copyright (C) 2026 JKX
// Included by Game_local.cpp. OpenJK also recognizes explicit team deathmatch starts.
namespace jkx {
static const char *ArenaStartsJK3MP( idPlayer *player ) {
	const char *preferred = NULL;
	if ( gameLocal.gameType == GAME_DUEL ) {
		preferred = "info_player_duel";
		if ( rvDuelGameState::PowerDuel( ) ) {
			const rvDuelGameState *duel = static_cast<const rvDuelGameState *>( gameLocal.mpGame.GetGameState( ) );
			const duelTeam_t	   role = duel ? duel->GetDuelTeam( player->entityNumber ) : duelTeam_t::UNASSIGNED;
			if ( role == duelTeam_t::LONE ) {
				return "info_player_duel1";
			}
			return role == duelTeam_t::DOUBLE ? "info_player_duel2" : NULL;
		}
	} else if ( gameLocal.gameType == GAME_TDM ) {
		preferred = player->team == TEAM_MARINE ? "info_player_start_red" : "info_player_start_blue";
	}
	return preferred;
}
}
