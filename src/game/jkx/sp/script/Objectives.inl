enum objectiveAction_t {
	OBJECTIVE_HIDE,
	OBJECTIVE_SHOW,
	OBJECTIVE_SUCCEED,
	OBJECTIVE_MISSION_FAILED,
	OBJECTIVE_CLEAR_ALL
};

enum objectiveState_t {
	OBJECTIVE_VISIBLE  = BIT( 0 ),
	OBJECTIVE_COMPLETE = BIT( 1 )
};

void idPlayer::RefreshObjectives( ) {
	if ( !IsJK2ForceWorld( ) || gameLocal.isMultiplayer || !spawnArgs.GetBool( "obj_initialized" ) ) {
		return;
	}
	const idDict *presentation = gameLocal.FindEntityDefDict( gameLocal.CampaignTitle( ) == jkx::GAME_JK3 ? "jk3_presentation" : "jk2_presentation", false );
	if ( presentation == NULL ) {
		return;
	}
	inventory.objectiveNames.Clear( );
	inventory.completedObjectives.Clear( );
	for ( const idKeyValue *objective = presentation->MatchPrefix( "objective_" ); objective != NULL;
		  objective					  = presentation->MatchPrefix( "objective_", objective ) ) {
		const char *id	  = objective->GetKey( ).c_str( ) + sizeof( "objective_" ) - 1;
		const int	state = spawnArgs.GetInt( va( "obj_%s", id ) );
		if ( ( state & OBJECTIVE_VISIBLE ) == 0 ) {
			continue;
		}
		idObjectiveInfo info;
		info.title		= common->GetLocalizedString( objective->GetValue( ) );
		info.screenshot = presentation->GetString( va( "image_%s", id ) );
		if ( state & OBJECTIVE_COMPLETE ) {
			inventory.completedObjectives.Append( info );
		} else {
			inventory.objectiveNames.Append( info );
		}
	}
	UpdateObjectiveInfo( );
}

bool idPlayer::SetObjective( const char *id, int action ) {
	if ( !IsJK2ForceWorld( ) || gameLocal.isMultiplayer || action < OBJECTIVE_HIDE || action > OBJECTIVE_CLEAR_ALL ) {
		return false;
	}
	const idDict *presentation = gameLocal.FindEntityDefDict( gameLocal.CampaignTitle( ) == jkx::GAME_JK3 ? "jk3_presentation" : "jk2_presentation", false );
	if ( presentation == NULL ) {
		return false;
	}
	if ( action == OBJECTIVE_MISSION_FAILED ) {
		const char *reason = presentation->GetString( va( "failure_%s", id ) );
		if ( reason[ 0 ] == '\0' ) {
			return false;
		}
		FailObjective( reason );
		return true;
	}
	if ( action == OBJECTIVE_CLEAR_ALL ) {
		while ( const idKeyValue *objective = spawnArgs.MatchPrefix( "obj_" ) ) {
			const idStr key = objective->GetKey( );
			spawnArgs.Delete( key );
		}
		spawnArgs.SetBool( "obj_initialized", true );
		RefreshObjectives( );
		if ( objectiveSystem != NULL ) {
			spawnArgs.Delete( "pending_objective_notice" );
			CancelEvents( &EV_Player_CloseObjectiveNotice );
			HideObjective( );
		}
		return true;
	}
	const char *title = presentation->GetString( va( "objective_%s", id ) );
	if ( title[ 0 ] == '\0' ) {
		return false;
	}
	const idStr key		 = va( "obj_%s", id );
	const int	previous = spawnArgs.GetInt( key );
	int			state	 = previous;
	switch ( action ) {
		case OBJECTIVE_HIDE:
			state &= ~OBJECTIVE_VISIBLE;
			break;
		case OBJECTIVE_SHOW:
			state = OBJECTIVE_VISIBLE;
			break;
		case OBJECTIVE_SUCCEED:
			state |= OBJECTIVE_COMPLETE;
			break;
	}
	spawnArgs.SetInt( key, state );
	spawnArgs.SetBool( "obj_initialized", true );
	RefreshObjectives( );
	if ( objectiveSystem != NULL && jkxClassicHud::ClassicHudActive( ) ) {
		if ( action == OBJECTIVE_SHOW || action == OBJECTIVE_SUCCEED ) {
			spawnArgs.SetBool( "pending_objective_notice", true );
			UpdateObjectiveNotice( *this );
		}
		return true;
	}
	if ( objectiveSystem != NULL && action == OBJECTIVE_SHOW ) {
		const char *image = presentation->GetString( va( "image_%s", id ) );
		objectiveSystem->SetStateString( "oq4_new_title", common->GetLocalizedString( title ) );
		objectiveSystem->SetStateString( "oq4_new_shot", Game_RetainedObjectiveShot( image ).c_str( ) );
		objectiveSystem->StateChanged( gameLocal.time );
		spawnArgs.SetBool( "pending_objective_notice", true );
		UpdateObjectiveNotice( *this, true );
	} else if ( objectiveSystem != NULL && action == OBJECTIVE_SUCCEED && state != previous &&
				( state & OBJECTIVE_VISIBLE ) ) {
		objectiveSystem->SetStateString( "oq4_done_title", common->GetLocalizedString( title ) );
		objectiveSystem->StateChanged( gameLocal.time );
		ShowObjective( "newObjectiveComplete" );
		CancelEvents( &EV_Player_CloseCompletedNotice );
		PostEventMS( &EV_Player_CloseCompletedNotice, 5000 );
	}
	return true;
}
