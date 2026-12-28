// Copyright (C) 2026 JKX
namespace jkx {

static bool ScoreClient( const idEntity *entity ) {
	return entity && ( entity->IsType( idPlayer::Type ) || entity->IsType( jkxNPC::Type ) ) &&
		   entity->GetGameTitle( ) != TITLE_UNSET;
}

void AddScore( idEntity *actor, int score ) {
	if ( gameLocal.isMultiplayer || !ScoreClient( actor ) ) {
		return;
	}
	// PERS_SCORE survives same-level respawns and saves. Neither game's
	// travel string carries the previous level's score into a fresh map.
	actor->spawnArgs.SetInt( "pers_score", actor->spawnArgs.GetInt( "pers_score" ) + score );
}

void ScoreDeath( idActor &victim, idEntity *attacker ) {
	if ( gameLocal.isMultiplayer || !ScoreClient( &victim ) ) {
		return;
	}
	if ( !ScoreClient( attacker ) ) {
		// player_die charges a world or object kill to the victim.
		AddScore( &victim, -1 );
		return;
	}
	const idActor *killer = static_cast<idActor *>( attacker );
	AddScore( attacker, killer == &victim || killer->team == victim.team ? -1 : 1 );
}

void NPCScore_f( const idCmdArgs &args ) {
	if ( !gameLocal.world || gameLocal.CampaignTitle( ) == TITLE_UNSET || idStr::Icmp( args.Argv( 1 ), "score" ) ) {
		return;
	}
	// Svcmd_NPC_f lists every client, including the player, with no name.
	const char *filter = args.Argv( 2 );
	for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
		const idEntity *actor = gameLocal.entities[ i ];
		if ( !ScoreClient( actor ) ) {
			continue;
		}
		const char *name = actor->spawnArgs.GetString( "source_targetname" );
		if ( !name[ 0 ] ) {
			name = actor->GetName( );
		}
		if ( filter[ 0 ] && idStr::Icmp( name, filter ) ) {
			continue;
		}
		gameLocal.Printf( "%s: %d\n", name, actor->spawnArgs.GetInt( "pers_score" ) );
		if ( filter[ 0 ] ) {
			return;
		}
	}
	if ( filter[ 0 ] ) {
		gameLocal.Warning( "NPC score - no such NPC %s", filter );
	}
}

} // namespace jkx
