#include "../../Game_local.h"
#include "../../../framework/GameDirPolicy.h"
#include "../../Projectile.h"
#include "../../vehicle/VehicleStatic.h"
#include "Relay.h"
#include "ScriptRunner.h"
#include "../vehicle/Emplaced.h"

const idEventDef EV_RelayExecute( "<jkxRelayExecute>", "E" );


CLASS_DECLARATION( idTarget, jkxRelay )
EVENT( EV_Activate, jkxRelay::Event_Activate )
EVENT( EV_RelayExecute, jkxRelay::Event_Relay )
END_CLASS

void jkxRelay::Spawn( ) {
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
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "title" ), "jk2" ) != 0 ) {
		return;
	}
	if ( firing || nextUse < 0 || gameLocal.time < nextUse || spawnArgs.GetBool( "inactive" ) ) {
		return;
	}
	if ( spawnArgs.FindKey( "counter_remaining" ) != NULL ) {
		const int remaining = spawnArgs.GetInt( "counter_remaining" );
		if ( remaining <= 0 ) {
			return;
		}
		spawnArgs.SetInt( "counter_remaining", remaining - 1 );
		if ( remaining == 1 ) {
			nextUse = -1;
		}
		Event_Relay( activator );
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
	Event_Relay( activator );
}

void jkxRelay::Event_Relay( idEntity *activator ) {
	if ( spawnArgs.GetBool( "checkpoint" ) ) {
		cmdSystem->BufferCommandText( CMD_EXEC_INSERT, "saveGame checkPoint\n" );
		return;
	}
	const idKeyValue *active = spawnArgs.FindKey( "set_active" );
	if ( active != NULL ) {
		const char *target	= spawnArgs.GetString( "source_target" );
		bool		matched = false;
		for ( int i = 0; i < ENTITYNUM_MAX_NORMAL && target[ 0 ] != '\0'; ++i ) {
			idEntity *entity = gameLocal.entities[ i ];
			if ( entity == NULL || idStr::Icmp( target, entity->spawnArgs.GetString( "source_targetname" ) ) != 0 ||
				 ( !entity->IsType( jkxRelay::Type ) && !entity->IsType( jkxScriptRunner::Type ) &&
				   !entity->IsType( jkxEmplaced::Type ) &&
				   !( entity->IsType( idTrigger_Hurt::Type ) && entity->spawnArgs.GetBool( "coolant_hurt" ) ) &&
				   !( entity->IsType( idTrigger_Multi::Type ) && entity->spawnArgs.GetBool( "brush_trigger" ) ) ) ) {
				continue;
			}
			const bool powered = spawnArgs.GetBool( "set_active" );
			if ( entity->IsType( jkxEmplaced::Type ) ) {
				static_cast<jkxEmplaced *>( entity )->SetPowered( powered );
			} else {
				entity->spawnArgs.SetBool( "inactive", !powered );
			}
			matched = true;
		}
		if ( !matched ) {
			gameLocal.Warning( "JKX_SOURCE_ACTIVE_EMPTY %s: '%s'", GetName( ), target );
		}
		return;
	}
	idEntityPtr<idEntity> self( this );
	firing					 = true;
	const bool	intermediate = spawnArgs.GetInt( "counter_remaining" ) > 0;
	const char *target		 = spawnArgs.GetString( intermediate ? "counter_target2" : "source_target" );
	const char *callback	 = spawnArgs.GetString( "function" );
	if ( !intermediate && callback[ 0 ] != '\0' ) {
		const function_t *function = FindTargetScript( callback, *this );
		if ( function != NULL ) {
			StartTargetScript( function, this, callback, *this );
		}
	}
	if ( target[ 0 ] != '\0' || ( !intermediate && callback[ 0 ] == '\0' ) ) {
		ActivateNamedTargets( target, GetName( ), activator );
	}
	idEntity *relay = self.GetEntity( );
	if ( relay != NULL ) {
		static_cast<jkxRelay *>( relay )->firing = false;
	}
}
