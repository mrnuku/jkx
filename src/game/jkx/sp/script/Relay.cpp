// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../../../framework/GameDirPolicy.h"
#include "../../../Projectile.h"
#include "Relay.h"
#include "../Score.h"
#include "../../entity/TargetPolicy.inl"

const idEventDef EV_RelayExecute( "<jkxRelayExecute>", "E" );
const idEventDef EV_RelayCheckpoint( "<jkxRelayCheckpoint>", "d" );


CLASS_DECLARATION( idTarget, jkxRelay )
EVENT( EV_Activate, jkxRelay::Event_Activate )
EVENT( EV_RelayExecute, jkxRelay::Event_UseGo )
EVENT( EV_RelayCheckpoint, jkxRelay::Event_Checkpoint )
END_CLASS

void jkxRelay::Spawn( ) {
	if ( spawnArgs.FindKey( "counter_remaining" ) ) {
		spawnArgs.SetInt( "counter_remaining", jkx::CounterStart( spawnArgs.GetInt( "counter_remaining" ) ) );
	}
	nextUse = 0;
	firing	= false;
}

void jkxRelay::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( nextUse );
}

void jkxRelay::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( nextUse );
	firing = false;
}

void jkxRelay::Event_Activate( idEntity *activator ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || gameLocal.gameTitle == jkx::TITLE_UNSET ) {
		return;
	}
	if ( firing || IsUseInactive( ) ) {
		return;
	}
	if ( spawnArgs.FindKey( "counter_remaining" ) != NULL ) {
		const int remaining = spawnArgs.GetInt( "counter_remaining" );
		if ( !remaining ) {
			return;
		}
		spawnArgs.SetInt( "counter_remaining", jkx::CounterPulse( remaining ) );
		Event_UseGo( activator );
		return;
	}
	if ( nextUse < 0 || gameLocal.time < nextUse ) {
		return;
	}
	const float delay = spawnArgs.GetFloat( "delay" );
	const float wait  = spawnArgs.GetFloat( "wait" );
	if ( !( delay >= 0 && delay <= 600 && wait >= -600 && wait <= 600 ) ) {
		gameLocal.Warning( "JKX relay '%s' has invalid timing", GetName( ) );
		return;
	}
	if ( delay > 0 ) {
		CancelEvents( &EV_RelayExecute );
		PostEventMS( &EV_RelayExecute, SEC2MS( delay ), activator );
		return;
	}
	nextUse = wait < 0 ? -1 : gameLocal.time + SEC2MS( wait );
	Event_UseGo( activator );
}

void jkxRelay::Event_UseGo( idEntity *activator ) {
	idEntityPtr<idEntity> self( this );
	firing					 = true;
	const bool	counter		 = spawnArgs.FindKey( "counter_remaining" ) != NULL;
	const bool	intermediate = spawnArgs.GetInt( "counter_remaining" ) != 0;
	const idStr target		 = spawnArgs.GetString( intermediate ? "counter_target2" : "source_target" );
	const idStr callback	 = spawnArgs.GetString( "function" );
	if ( !intermediate && callback[ 0 ] != '\0' ) {
		const function_t *function = FindTargetScript( callback, *this );
		if ( function != NULL ) {
			RunTargetScript( function, this, callback, *this );
		}
	}
	if ( !self.GetEntity( ) ) {
		return;
	}
	if ( counter && !intermediate && ( spawnArgs.GetInt( "source_spawnflags" ) & 128 ) ) {
		SetInactive( true );
	}
	if ( spawnArgs.FindKey( "set_active" ) ) {
		// target_activate_use and target_deactivate_use start BSET_USE first.
		SetActiveState( target, spawnArgs.GetBool( "set_active" ) );
	} else if ( spawnArgs.GetBool( "award_score" ) ) {
		// Use_Target_Score starts BSET_USE before crediting the activator.
		const int count = spawnArgs.GetInt( "count" );
		jkx::AddScore( activator, count ? count : 1 );
	} else if ( spawnArgs.GetBool( "checkpoint" ) ) {
		// Raven target_autosave_use gives BSET_USE two frames. The native
		// console can drain a wait before the first script tick at high FPS.
		idPlayer *player = gameLocal.GetLocalPlayer( );
		if ( player ) {
			player->playerView.ShowCheckpointNotice( );
		}
		PostEventMS( &EV_RelayCheckpoint, 1, gameLocal.framenum + 2 );
	} else if ( target[ 0 ] != '\0' || ( !intermediate && callback[ 0 ] == '\0' ) ) {
		ActivateNamedTargets( target, GetName( ), activator );
	}
	idEntity *relay = self.GetEntity( );
	if ( relay != NULL ) {
		if ( counter && !intermediate ) {
			jkx::RearmCounter( relay->spawnArgs );
		}
		static_cast<jkxRelay *>( relay )->firing = false;
	}
}

void jkxRelay::Event_Checkpoint( int frame ) {
	if ( gameLocal.framenum < frame ) {
		PostEventMS( &EV_RelayCheckpoint, 1, frame );
		return;
	}
	cmdSystem->BufferCommandText( CMD_EXEC_INSERT, "saveGame checkPoint\n" );
}
