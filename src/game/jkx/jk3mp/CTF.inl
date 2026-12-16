// Included by Game_local.cpp. The active side chooses a retail pool before Q4 places the player.
namespace jkx {
static idPlayerStart *SelectCTFSpawnPoint( idPlayer *player, const idList<idPlayerStart *> &starts ) {
	const char	  *role	 = player->team == TEAM_MARINE
							   ? ( player->useInitialSpawns ? "team_CTF_redplayer" : "team_CTF_redspawn" )
							   : ( player->useInitialSpawns ? "team_CTF_blueplayer" : "team_CTF_bluespawn" );
	idPlayerStart *first = NULL;
	idStaticList<idPlayerStart *, 32> available;
	for ( int i = 0; i < starts.Num( ) && available.Num( ) < 32; ++i ) {
		idPlayerStart *spot = starts[ i ];
		if ( spot->GetInstance( ) != player->GetInstance( ) ||
			 idStr::Icmp( spot->spawnArgs.GetString( "arena_start" ), role ) ) {
			continue;
		}
		if ( !first ) {
			first = spot;
		}
		if ( !gameLocal.SpotWouldTelefrag( player, spot ) ) {
			available.Append( spot );
		}
	}
	idPlayerStart *chosen = available.Num( ) ? available[ gameLocal.random.RandomInt( available.Num( ) ) ] : first;
	if ( chosen && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_CTF_START slot=%d team=%d role=%s entity=%s candidates=%d\n", player->entityNumber,
						  player->team, role, chosen->GetName( ), available.Num( ) );
	}
	return chosen;
}
}
