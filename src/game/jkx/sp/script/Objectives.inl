// Copyright (C) 2026 JKX
#include "ObjectiveState.h"
#include "../hud/Notice.h"
#include "../../jk3sp/script/Prisoner.h"
#include "../../jk3sp/script/MissionFailure.h"

static idStr ObjectiveTitle( const char *id, const char *title ) {
	const char *text = common->GetLocalizedString( title );
	if ( gameLocal.CampaignTitle( ) != jkx::GAME_JK3 || idStr::Icmp( id, "T2_RANCOR_OBJ5" ) || !gameLocal.world ) {
		return text;
	}
	const idDict &args	   = gameLocal.world->spawnArgs;
	const int	  values[] = { args.GetInt( jkx::prisonerCurrentJK3 ), args.GetInt( jkx::prisonerMaximumJK3 ) };
	idStr		  formatted;
	int			  slot = 0;
	for ( const char *at = text; *at; ++at ) {
		if ( at[ 0 ] == '%' && at[ 1 ] == 'd' && slot < 2 ) {
			formatted.Append( va( "%d", values[ slot++ ] ) );
			++at;
		} else {
			formatted.Append( *at );
		}
	}
	return formatted;
}

static const idDict *MissionPresentation( ) {
	if ( !gameLocal.world ) {
		return NULL;
	}
	switch ( gameLocal.CampaignTitle( ) ) {
		case jkx::GAME_JK2:
			return gameLocal.FindEntityDefDict( "jk2_presentation", false );
		case jkx::GAME_JK3:
			return gameLocal.FindEntityDefDict( "jk3_presentation", false );
		default:
			return NULL;
	}
}

void idPlayer::SetPendingObjectives( ) {
	if ( !spawnArgs.GetBool( "obj_initialized" ) ) {
		return;
	}
	const idDict *presentation = MissionPresentation( );
	if ( !presentation ) {
		return;
	}
	// Only declared objectives are slots. The obj_ prefix also contains campaign metadata.
	bool changed = false;
	for ( const idKeyValue *entry = presentation->MatchPrefix( "objective_" ); entry;
		  entry					  = presentation->MatchPrefix( "objective_", entry ) ) {
		const char *id	  = entry->GetKey( ).c_str( ) + sizeof( "objective_" ) - 1;
		const idStr key	  = va( "obj_%s", id );
		const int	state = spawnArgs.GetInt( key );
		if ( !jkx::PendingObjective( state ) ) {
			continue;
		}
		spawnArgs.SetInt( key, jkx::ObjectiveState( state, jkx::OBJECTIVE_FAIL ) );
		if ( gameLocal.CampaignTitle( ) == jkx::GAME_JK3 && !idStr::Icmp( id, "LIGHTSIDE_OBJ" ) ) {
			spawnArgs.SetInt( "obj_alignment", 2 );
		}
		changed = true;
	}
	if ( changed ) {
		RefreshObjectives( );
	}
}

void idPlayer::RefreshObjectives( ) {
	if ( !spawnArgs.GetBool( "obj_initialized" ) ) {
		return;
	}
	const idDict *presentation = MissionPresentation( );
	if ( presentation == NULL ) {
		return;
	}
	inventory.objectiveNames.Clear( );
	inventory.completedObjectives.Clear( );
	for ( const idKeyValue *objective = presentation->MatchPrefix( "objective_" ); objective != NULL;
		  objective					  = presentation->MatchPrefix( "objective_", objective ) ) {
		const char *id	  = objective->GetKey( ).c_str( ) + sizeof( "objective_" ) - 1;
		const int	state = spawnArgs.GetInt( va( "obj_%s", id ) );
		if ( ( state & jkx::OBJECTIVE_VISIBLE ) == 0 || ( state & jkx::OBJECTIVE_FAILED ) ) {
			continue;
		}
		idObjectiveInfo info;
		info.title		= ObjectiveTitle( id, objective->GetValue( ) );
		info.screenshot = presentation->GetString( va( "image_%s", id ) );
		if ( state & jkx::OBJECTIVE_COMPLETE ) {
			inventory.completedObjectives.Append( info );
		} else {
			inventory.objectiveNames.Append( info );
		}
	}
	// A scripted update is not another UI_DataPadMenu activation. Keep
	// the current tab and selection while updating its mission contents.
	if ( objectiveSystemOpen && objectiveSystem && jkxClassicHud::ClassicHudActive( ) &&
		 cvarSystem->GetCVarBool( "ui_retained" ) && cvarSystem->GetCVarInteger( "ui_hudLayout" ) != 0 ) {
		jkxDatapad::UpdateMissionPage( *this, objectiveSystem->GetStateInt( "mission_first" ) );
		objectiveSystem->StateChanged( gameLocal.time );
	} else {
		UpdateObjectiveInfo( );
	}
}

bool idPlayer::SetObjective( const char *id, int action ) {
	if ( action < jkx::OBJECTIVE_HIDE || action > jkx::OBJECTIVE_STATUS_TEXT ||
		 ( action == jkx::OBJECTIVE_SUCCEED_SILENT && gameLocal.CampaignTitle( ) != jkx::GAME_JK3 ) ) {
		return false;
	}
	const idDict *presentation = MissionPresentation( );
	if ( presentation == NULL ) {
		return false;
	}
	if ( action == jkx::OBJECTIVE_STATUS_TEXT || action == jkx::OBJECTIVE_MISSION_FAILED ) {
		idStr reason = presentation->GetString( va( "failure_%s", id ) );
		// Earlier Academy presentations only list names present in SP_INGAME.
		if ( reason.IsEmpty( ) && gameLocal.CampaignTitle( ) == jkx::GAME_JK3 ) {
			const int inherited = jkx::InheritedFailureJK3SP( id );
			if ( inherited ) {
				reason = va( "#str_%d", inherited );
			}
		}
		if ( action == jkx::OBJECTIVE_STATUS_TEXT ) {
			// Q3_SetStatusText selects a future message without killing the player.
			// Both titles use the failure table, not a separate STAT_* label.
			if ( reason.IsEmpty( ) ) {
				gameLocal.Warning( "No mission status text for '%s'", id );
			}
			spawnArgs.Set( "mission_status_reason", reason );
			return true;
		}
		if ( reason.IsEmpty( ) ) {
			return false;
		}
		// Explicit failure supersedes a pending status, even on an earlier death.
		spawnArgs.Set( "mission_status_reason", reason );
		spawnArgs.SetBool( "missionStatusShow", true );
		GuiltDeath( reason );
		return true;
	}
	if ( action == jkx::OBJECTIVE_CLEAR_ALL ) {
		while ( const idKeyValue *objective = spawnArgs.MatchPrefix( "obj_" ) ) {
			const idStr key = objective->GetKey( );
			spawnArgs.Delete( key );
		}
		spawnArgs.SetBool( "obj_initialized", true );
		RefreshObjectives( );
		if ( objectiveSystem != NULL ) {
			spawnArgs.Delete( "pending_objective_notice" );
			spawnArgs.Delete( "datapad_objective_update" );
			spawnArgs.Delete( "datapad_power_update" );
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
	const int	state	 = jkx::ObjectiveState( previous, action );
	spawnArgs.SetInt( key, state );
	if ( gameLocal.CampaignTitle( ) == jkx::GAME_JK3 && !idStr::Icmp( id, "LIGHTSIDE_OBJ" ) ) {
		// Raven's Q3_SetObjective checks allegiance only when this command
		// fails LIGHTSIDE_OBJ. A bulk failure or display change only publishes status.
		// Q3_GetFloat exposes the status independent of datapad visibility.
		const int status = ( state & jkx::OBJECTIVE_FAILED ) ? 2 : ( state & jkx::OBJECTIVE_COMPLETE ) ? 1 : 0;
		spawnArgs.SetInt( "obj_alignment", status );
		if ( action == jkx::OBJECTIVE_FAIL ) {
			jkx::CheckPlayerDarkSideJK3( *this );
		}
	}
	spawnArgs.SetBool( "obj_initialized", true );
	RefreshObjectives( );
	if ( objectiveSystem != NULL && jkxClassicHud::ClassicHudActive( ) ) {
		if ( action == jkx::OBJECTIVE_SHOW || action == jkx::OBJECTIVE_SUCCEED ) {
			spawnArgs.SetBool( "datapad_objective_update", true );
		}
		if ( jkx::ObjectiveNoticeSP( action, state ) ) {
			spawnArgs.SetBool( "pending_objective_notice", true );
			UpdateObjectiveNotice( *this );
		}
		return true;
	}
	if ( objectiveSystem != NULL && action == jkx::OBJECTIVE_SHOW ) {
		const char *image = presentation->GetString( va( "image_%s", id ) );
		objectiveSystem->SetStateString( "oq4_new_title", ObjectiveTitle( id, title ) );
		objectiveSystem->SetStateString( "oq4_new_shot", Game_RetainedObjectiveShot( image ).c_str( ) );
		objectiveSystem->StateChanged( gameLocal.time );
		spawnArgs.SetBool( "pending_objective_notice", true );
		UpdateObjectiveNotice( *this, true );
	} else if ( objectiveSystem != NULL && action == jkx::OBJECTIVE_SUCCEED && state != previous &&
				( state & jkx::OBJECTIVE_VISIBLE ) ) {
		objectiveSystem->SetStateString( "oq4_done_title", ObjectiveTitle( id, title ) );
		objectiveSystem->StateChanged( gameLocal.time );
		ShowObjective( "newObjectiveComplete" );
		CancelEvents( &EV_Player_CloseCompletedNotice );
		PostEventMS( &EV_Player_CloseCompletedNotice, 5000 );
	}
	return true;
}
