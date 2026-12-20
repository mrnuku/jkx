#include "../../../Game_local.h"
#include "../../../../framework/GameDirPolicy.h"
#include "../../../Projectile.h"
#include "../../../vehicle/VehicleStatic.h"
#include "ScriptRunner.h"

extern const idEventDef AI_SetNamedEnemy;
const idEventDef EV_RunnerExecute( "<jkxRunnerExecute>", "E" );


CLASS_DECLARATION( idTarget, jkxScriptRunner )
EVENT( AI_SetNamedEnemy, jkxScriptRunner::Event_SetNamedEnemy )
EVENT( EV_Activate, jkxScriptRunner::Event_Use )
EVENT( EV_RunnerExecute, jkxScriptRunner::Event_Run )
EVENT( EV_SetUseScript, jkxScriptRunner::Event_SetUseScript )
END_CLASS

void jkxScriptRunner::Spawn( ) {
	count = spawnArgs.GetInt( "count", "1" );
	if ( count == 0 ) {
		count = 1;
	}
	nextUseTime		   = 0;
	pending			   = false;
	useScriptSelection = -1;
	if ( TargetExcludedOnSkill( spawnArgs ) ) {
		spawnArgs.Delete( "source_targetname" );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	if ( spawnArgs.GetBool( "world_spawn" ) && gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET ) {
		// G_SpawnEntitiesFromString gives the world's spawnscript its own
		// ICARUS owner after map population. It has no use handler or
		// activator and runs once, 100 ms after the level starts.
		count	= 1;
		pending = true;
		PostEventMS( &EV_RunnerExecute, 100, static_cast<idEntity *>( NULL ) );
	}
}

void jkxScriptRunner::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( count );
	savefile->WriteInt( nextUseTime );
	savefile->WriteBool( pending );
	savefile->WriteInt( useScriptSelection );
}

void jkxScriptRunner::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( count );
	savefile->ReadInt( nextUseTime );
	// Raven's ReadGEntities loads timers before resuming ICARUS. Here the restored
	// event already carries the deadline and activator. Posting it again would run the use twice.
	savefile->ReadBool( pending );
	savefile->ReadInt( useScriptSelection );
}

void jkxScriptRunner::Event_SetNamedEnemy( const char *target ) {
	if ( !gameLocal.world || gameLocal.CampaignTitle( ) == jkx::TITLE_UNSET || !*target ) {
		idThread::ReturnInt( 0 );
		return;
	}
	// Q3_SetEnemy also accepts a non-NPC owner. G_Find uses targetname
	// in entity order and deliberately allows dead targets.
	if ( !idStr::Icmp( target, "none" ) || !idStr::Icmp( target, "null" ) ) {
		spawnArgs.Delete( "script_enemy" );
	} else {
		for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
			idEntity *candidate = gameLocal.entities[ i ];
			if ( candidate && !idStr::Icmp( target, candidate->spawnArgs.GetString( "source_targetname" ) ) ) {
				spawnArgs.SetInt( "script_enemy", gameLocal.GetSpawnId( candidate ) );
				idThread::ReturnInt( 1 );
				return;
			}
		}
		gameLocal.Warning( "JKX_ENEMY_INVALID on '%s' (target '%s')", GetName( ), target );
	}
	idThread::ReturnInt( 1 );
}

void jkxScriptRunner::Event_SetUseScript( float selection ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || gameLocal.gameTitle == jkx::TITLE_UNSET ||
		 !spawnArgs.GetBool( "allow_use_script_switch" ) || !( selection == 0.0f || selection == 1.0f ) ) {
		gameLocal.Warning( "JKX runner '%s' rejected use script selection %g", GetName( ), selection );
		idThread::ReturnInt( 0 );
		return;
	}
	if ( selection == 1.0f && FindTargetScript( spawnArgs.GetString( "alternate_use_script" ), *this ) == NULL ) {
		idThread::ReturnInt( 0 );
		return;
	}
	useScriptSelection = int( selection );
	idThread::ReturnInt( 1 );
}

void jkxScriptRunner::Event_Use( idEntity *activator ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || gameLocal.gameTitle == jkx::TITLE_UNSET ) {
		return;
	}
	if ( pending || useScriptSelection == 0 || gameLocal.time < nextUseTime || count == 0 ||
		 spawnArgs.GetBool( "inactive" ) || spawnArgs.GetBool( "world_spawn" ) ) {
		return;
	}
	const float delay = spawnArgs.GetFloat( "delay" );
	if ( !( delay >= 0 && delay <= 600 ) ) {
		gameLocal.Warning( "JKX script runner '%s' has invalid delay", GetName( ) );
		return;
	}
	if ( delay == 0 ) {
		Event_Run( activator );
		return;
	}
	pending = true;
	PostEventMS( &EV_RunnerExecute, SEC2MS( delay ), activator );
}

void jkxScriptRunner::Event_Run( idEntity *activator ) {
	pending = false;
	if ( useScriptSelection == 0 ) {
		return;
	}
	const char		 *name	   = spawnArgs.GetString( useScriptSelection == 1 ? "alternate_use_script" : "function" );
	const function_t *function = FindTargetScript( name, *this );
	if ( function == NULL ) {
		return;
	}
	idEntity *owner = !spawnArgs.GetBool( "world_spawn" ) && spawnArgs.GetBool( "run_on_activator" ) ? activator : this;
	const float wait  = spawnArgs.GetFloat( "wait" );
	if ( owner == NULL || !( wait >= 0 && wait <= 600 ) ) {
		gameLocal.Warning( "JKX script runner '%s' has no owner or has invalid wait", GetName( ) );
		return;
	}
	if ( count > 0 ) {
		--count;
	}
	nextUseTime = gameLocal.time + SEC2MS( wait );
	RunTargetScript( function, owner, name, *this );
}
