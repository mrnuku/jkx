#include "../../../Game_local.h"
#include "../../../../framework/GameDirPolicy.h"
#include "../../../Projectile.h"
#include "../../../vehicle/VehicleStatic.h"
#include "ScriptRunner.h"
#include "../../entity/TargetActions.h"
#include "../../entity/TargetPolicy.h"

extern const idEventDef AI_SetNamedEnemy;
const idEventDef		EV_RunnerExecute( "<jkxRunnerExecute>", "E" );


CLASS_DECLARATION( idTarget, jkxScriptRunner )
EVENT( AI_SetNamedEnemy, jkxScriptRunner::Event_SetNamedEnemy )
EVENT( EV_Activate, jkxScriptRunner::Event_Use )
EVENT( EV_RunnerExecute, jkxScriptRunner::Event_Run )
EVENT( EV_SetUseScript, jkxScriptRunner::Event_SetUseScript )
END_CLASS

void jkxScriptRunner::Spawn( ) {
	if ( !spawnArgs.GetInt( "count" ) ) {
		spawnArgs.SetInt( "count", 1 );
	}
	nextUseTime		   = 0;
	pending			   = false;
	useScriptSelection = -1;
	if ( !gameLocal.isMultiplayer && TargetExcludedOnSkill( spawnArgs ) ) {
		spawnArgs.Delete( "source_targetname" );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	if ( spawnArgs.GetBool( "world_spawn" ) &&
		 jkx::TargetScriptAuthority( gameLocal.GameVariant( ), gameLocal.isClient ) ) {
		// G_SpawnEntitiesFromString gives the world's spawnscript its own
		// ICARUS owner after map population. It has no use handler or
		// activator and runs once, 100 ms after the level starts.
		spawnArgs.SetInt( "count", 1 );
		pending = true;
		PostEventMS( &EV_RunnerExecute, 100, static_cast<idEntity *>( NULL ) );
	}
}

void jkxScriptRunner::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( spawnArgs.GetInt( "count" ) );
	savefile->WriteInt( nextUseTime );
	savefile->WriteBool( pending );
	savefile->WriteInt( useScriptSelection );
}

void jkxScriptRunner::Restore( idRestoreGame *savefile ) {
	int count;
	savefile->ReadInt( count );
	spawnArgs.SetInt( "count", count );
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
	if ( !gameLocal.world || !jkx::TargetScriptAuthority( gameLocal.GameVariant( ), gameLocal.isClient ) ||
		 ( gameLocal.isMultiplayer && GetGameTitle( ) != jkx::GAME_JK3 ) ||
		 !jkx::RunnerSelection( gameLocal.GameVariant( ), spawnArgs.GetBool( "allow_use_script_switch" ),
								selection ) ) {
		gameLocal.Warning( "JKX runner '%s' rejected use script selection %g", GetName( ), selection );
		idThread::ReturnInt( 0 );
		return;
	}
	if ( selection == 1.0f && FindTargetScript( spawnArgs.GetString( "alternate_use_script" ), *this ) == NULL ) {
		idThread::ReturnInt( 0 );
		return;
	}
	spawnArgs.Delete( "script_use_override" );
	useScriptSelection = int( selection );
	idThread::ReturnInt( 1 );
}

void jkxScriptRunner::Event_Use( idEntity *activator ) {
	if ( !gameLocal.world || !jkx::TargetScriptAuthority( gameLocal.GameVariant( ), gameLocal.isClient ) ||
		 ( gameLocal.isMultiplayer &&
		   ( GetGameTitle( ) != jkx::GAME_JK3 || ( activator && activator->GetInstance( ) != GetInstance( ) ) ) ) ) {
		return;
	}
	if ( gameLocal.time < nextUseTime || IsUseInactive( ) || spawnArgs.GetBool( "use_disabled" ) ||
		 spawnArgs.GetBool( "world_spawn" ) ) {
		return;
	}
	const float delay = spawnArgs.GetFloat( "delay" );
	if ( !( delay >= 0 && delay <= 600 ) ) {
		gameLocal.Warning( "JKX script runner '%s' has invalid delay", GetName( ) );
		return;
	}
	if ( pending ) {
		// Older saves store the deadline only on the pending native event.
		if ( !nextUseTime ) {
			return;
		}
		CancelEvents( &EV_RunnerExecute );
	}
	const int delayMS = int( SEC2MS( delay ) );
	if ( !delayMS ) {
		pending = false;
		Event_Run( activator );
		return;
	}
	pending		= true;
	nextUseTime = gameLocal.time + delayMS;
	PostEventMS( &EV_RunnerExecute, delayMS, activator );
}

void jkxScriptRunner::Event_Run( idEntity *activator ) {
	const bool delayed = pending;
	pending			   = false;
	nextUseTime		   = 0;
	if ( !jkx::TargetScriptAuthority( gameLocal.GameVariant( ), gameLocal.isClient ) ) {
		return;
	}
	int count = spawnArgs.GetInt( "count" );
	if ( !jkx::ConsumeRunnerCount( count ) ) {
		spawnArgs.SetBool( "use_disabled", true );
		spawnArgs.Delete( "function" );
		return;
	}
	spawnArgs.SetInt( "count", count );
	const bool	world	  = spawnArgs.GetBool( "world_spawn" );
	const idStr name =
		jkx::RunnerCallback( spawnArgs.GetBool( "script_use_override" ), useScriptSelection,
							 spawnArgs.GetString( "function" ), spawnArgs.GetString( "alternate_use_script" ) );
	if ( !name.IsEmpty( ) ) {
		idEntity *owner = !world && spawnArgs.GetBool( "run_on_activator" ) ? activator : this;
		if ( !owner || ( gameLocal.isMultiplayer && owner->GetInstance( ) != GetInstance( ) ) ) {
			gameLocal.Warning( "JKX script runner '%s' has no valid owner", GetName( ) );
			return;
		}
		const function_t *function = FindTargetScript( name, *this );
		if ( function ) {
			RunTargetScript( function, owner, name, *this );
		}
	}
	const float wait = spawnArgs.GetFloat( "wait" );
	if ( !( wait >= -600 && wait <= 600 ) ) {
		gameLocal.Warning( "JKX script runner '%s' has invalid wait", GetName( ) );
		return;
	}
	const int waitMS = int( SEC2MS( wait ) );
	nextUseTime		 = gameLocal.time + waitMS;
	if ( jkx::RepeatRunner( delayed, world, waitMS, nextUseTime ) ) {
		pending = true;
		PostEventMS( &EV_RunnerExecute, Max( waitMS, 1 ), activator );
	}
}
