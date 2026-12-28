// Copyright (C) 2026 JKX
// Saga and Siege dispatch the objective group before completing the round objective.
void jkxSiegeTarget::UseTargets( idEntity *activator ) {
	const int					objective = spawnArgs.GetInt( "objective" );
	const int					side	  = spawnArgs.GetInt( "side" );
	const bool					log		  = cvarSystem->GetCVarBool( "d_predictionLog" );
	idEntityPtr<jkxSiegeTarget> self( this );
	idEntityPtr<idEntity>		user( activator );
	if ( objective ) {
		if ( !visibleOnRadar ) {
			SetRadar( true );
			if ( log ) {
				gameLocal.Printf( "JKX_SIEGE_REVEAL side=%d objective=%d\n", side, objective );
			}
			return;
		}
		const idDict *map = MultiplayerResolveMapDecl( gameLocal.serverInfo.GetString( "si_map" ) );
		if ( !map || !map->FindKey( va( "siege%d_obj%d_final", side, objective ) ) ) {
			gameLocal.Warning( "Missing Siege definition for %s", GetName( ) );
			return;
		}
		const idStr group = map->GetString( va( "siege%d_obj%d_target", side, objective ) );
		// UseSiegeTarget and UseSagaTarget both require an activator, but
		// an uncredited objective can still advance the round.
		if ( activator && !group.IsEmpty( ) ) {
			ActivateNamedTargets( group, GetName( ), activator );
			if ( !self.GetEntity( ) ) {
				return;
			}
		}
	} else if ( remaining > 0 ) {
		--remaining;
		if ( log ) {
			gameLocal.Printf( "JKX_SIEGE_COUNTER entity=%s remaining=%d\n", GetName( ), remaining );
		}
	} else if ( spawnArgs.GetFloat( "wait" ) == -1 ) {
		PostEventMS( &EV_Remove, 0 );
	}
	const idStr target = spawnArgs.GetString( remaining > 0 ? "counter_target2" : "source_target" );
	if ( ( !objective || user.GetEntity( ) ) && ( !target.IsEmpty( ) || ( !objective && remaining <= 0 ) ) ) {
		ActivateNamedTargets( target, GetName( ), user.GetEntity( ) );
	}
	if ( objective ) {
		gameLocal.mpGame.CompleteObjectiveMP( side, objective, user.GetEntity( ) );
	}
	if ( objective && self.GetEntity( ) && log ) {
		gameLocal.Printf( "JKX_SIEGE_OBJECTIVE side=%d objective=%d\n", side, objective );
	}
}
