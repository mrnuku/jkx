// Included by Game_local.cpp. Keep the SDK instance, hull test and distance sort.
namespace jkx {
static void CollectArenaStarts( idPlayer *player, const char *name, idList<idPlayerStart *> &starts,
								idPlayerStart *&first ) {
	for ( idEntity *entity = gameLocal.FindEntityUsingDef( NULL, name ); entity;
		  entity		   = gameLocal.FindEntityUsingDef( entity, name ) ) {
		if ( entity->GetInstance( ) != player->GetInstance( ) || !entity->IsType( idPlayerStart::Type ) ) {
			continue;
		}
		if ( !first ) {
			first = static_cast<idPlayerStart *>( entity );
		}
		idPlayerStart *spot = static_cast<idPlayerStart *>( entity );
		if ( gameLocal.SpotWouldTelefrag( player, spot ) ||
			 spot->spawnArgs.GetBool( player->IsBot( ) ? "nobots" : "nohumans" ) ) {
			continue;
		}
		starts.Append( spot );
	}
}

static void ArenaStartsJK3MP( idPlayer *player, idList<idPlayerStart *> &starts ) {
	const char *preferred = NULL;
	if ( gameLocal.gameType == GAME_DUEL ) {
		preferred = "info_player_duel";
		if ( rvDuelGameState::PowerDuel( ) ) {
			const rvDuelGameState *duel = static_cast<const rvDuelGameState *>( gameLocal.mpGame.GetGameState( ) );
			preferred =
				duel && duel->GetContender( 0 ) == player->entityNumber ? "info_player_duel1" : "info_player_duel2";
		}
	} else if ( gameLocal.gameType == GAME_TDM ) {
		preferred = player->team == TEAM_MARINE ? "info_player_start_red" : "info_player_start_blue";
	}
	idPlayerStart *first = NULL;
	if ( preferred ) {
		CollectArenaStarts( player, preferred, starts, first );
		if ( starts.Num( ) ) {
			return;
		}
		// Raven SelectDuelSpawnPoint retries ordinary starts when the role pool is blocked.
		// Forget the first duel spot too. Only the first ordinary spot is a last resort.
		first = NULL;
	}
	// Academy SP_info_player_start aliases ordinary starts to deathmatch.
	CollectArenaStarts( player, "info_player_deathmatch", starts, first );
	CollectArenaStarts( player, "info_player_start", starts, first );
	if ( !starts.Num( ) && first ) {
		starts.Append( first );
	}
}
}
