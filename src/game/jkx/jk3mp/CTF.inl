// Included by Game_local.cpp. The active side chooses a retail pool before Q4 places the player.
namespace jkx {
static idPlayerStart *SelectRandomTeamSpawnPoint( idPlayer *player, const idList<idPlayerStart *> &starts,
												  bool siege ) {
	const char	  *role	 = player->team == TEAM_MARINE
							   ? ( player->useInitialSpawns ? "team_CTF_redplayer" : "team_CTF_redspawn" )
							   : ( player->useInitialSpawns ? "team_CTF_blueplayer" : "team_CTF_bluespawn" );
	if ( siege ) {
		role = SiegeSpawnRole( player->team );
	}
	// Raven SelectRandomTeamSpawnPoint filters disabled Siege starts because several
	// sets can coexist. Remember the first matching point before filtering for the
	// exhausted-pool fallback, even when no point in the group is enabled.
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
		if ( ( !siege || !spot->spawnArgs.GetBool( "startoff" ) ) && !gameLocal.SpotWouldTelefrag( player, spot ) ) {
			available.Append( spot );
		}
	}
	idPlayerStart *chosen = available.Num( ) ? available[ gameLocal.random.RandomInt( available.Num( ) ) ] : first;
	if ( chosen && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_%s_START slot=%d team=%d role=%s entity=%s candidates=%d\n", siege ? "SIEGE" : "CTF",
						  player->entityNumber, player->team, role, chosen->GetName( ), available.Num( ) );
	}
	return chosen;
}
}
