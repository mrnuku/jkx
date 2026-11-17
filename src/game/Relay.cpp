#include "Game_local.h"
#include "../framework/GameDirPolicy.h"
#include "Projectile.h"
#include "vehicle/VehicleStatic.h"
#include "Relay.h"
#include "ScriptRunner.h"
#include "vehicle/Emplaced.h"

const idEventDef EV_JKXRelayExecute( "<jkxRelayExecute>", "E" );


CLASS_DECLARATION( idTarget, idTarget_JKXRelay )
EVENT( EV_Activate, idTarget_JKXRelay::Event_Activate )
EVENT( EV_JKXRelayExecute, idTarget_JKXRelay::Event_Relay )
END_CLASS

void idTarget_JKXRelay::Spawn( ) {
	nextUse = 0;
	firing	= false;
}

void idTarget_JKXRelay::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( nextUse );
}

void idTarget_JKXRelay::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( nextUse );
	firing = false;
}

void idTarget_JKXRelay::Event_Activate( idEntity *activator ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 ) {
		return;
	}
	if ( firing || nextUse < 0 || gameLocal.time < nextUse || spawnArgs.GetBool( "jkx_inactive" ) ) {
		return;
	}
	if ( spawnArgs.FindKey( "jkx_counter_remaining" ) != NULL ) {
		const int remaining = spawnArgs.GetInt( "jkx_counter_remaining" );
		if ( remaining <= 0 ) {
			return;
		}
		spawnArgs.SetInt( "jkx_counter_remaining", remaining - 1 );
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
		CancelEvents( &EV_JKXRelayExecute );
		PostEventMS( &EV_JKXRelayExecute, SEC2MS( delay ), activator );
		return;
	}
	nextUse = wait < 0 ? -1 : gameLocal.time + SEC2MS( wait );
	Event_Relay( activator );
}

void idTarget_JKXRelay::Event_Relay( idEntity *activator ) {
	if ( spawnArgs.GetBool( "jkx_checkpoint" ) ) {
		cmdSystem->BufferCommandText( CMD_EXEC_INSERT, "saveGame checkPoint\n" );
		return;
	}
	const idKeyValue *active = spawnArgs.FindKey( "jkx_set_active" );
	if ( active != NULL ) {
		const char *target	= spawnArgs.GetString( "jkx_source_target" );
		bool		matched = false;
		for ( int i = 0; i < ENTITYNUM_MAX_NORMAL && target[ 0 ] != '\0'; ++i ) {
			idEntity *entity = gameLocal.entities[ i ];
			if ( entity == NULL || idStr::Icmp( target, entity->spawnArgs.GetString( "jkx_source_targetname" ) ) != 0 ||
				 ( !entity->IsType( idTarget_JKXRelay::Type ) && !entity->IsType( idTarget_JKXScriptRunner::Type ) &&
				   !entity->IsType( rvJKXEmplaced::Type ) &&
				   !( entity->IsType( idTrigger_Hurt::Type ) && entity->spawnArgs.GetBool( "jkx_coolant_hurt" ) ) &&
				   !( entity->IsType( idTrigger_Multi::Type ) &&
					  entity->spawnArgs.GetBool( "jkx_brush_trigger" ) ) ) ) {
				continue;
			}
			const bool powered = spawnArgs.GetBool( "jkx_set_active" );
			if ( entity->IsType( rvJKXEmplaced::Type ) ) {
				static_cast<rvJKXEmplaced *>( entity )->SetJKXPowered( powered );
			} else {
				entity->spawnArgs.SetBool( "jkx_inactive", !powered );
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
	const bool	intermediate = spawnArgs.GetInt( "jkx_counter_remaining" ) > 0;
	const char *target		 = spawnArgs.GetString( intermediate ? "jkx_counter_target2" : "jkx_source_target" );
	const char *callback	 = spawnArgs.GetString( "jkx_function" );
	if ( !intermediate && callback[ 0 ] != '\0' ) {
		const function_t *function = FindJKXTargetScript( callback, *this );
		if ( function != NULL ) {
			StartJKXTargetScript( function, this, callback, *this );
		}
	}
	if ( target[ 0 ] != '\0' || ( !intermediate && callback[ 0 ] == '\0' ) ) {
		ActivateJKXNamedTargets( target, GetName( ), activator );
	}
	idEntity *relay = self.GetEntity( );
	if ( relay != NULL ) {
		static_cast<idTarget_JKXRelay *>( relay )->firing = false;
	}
}
