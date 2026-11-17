#include "Game_local.h"
#include "../framework/GameDirPolicy.h"
#include "Projectile.h"
#include "vehicle/VehicleStatic.h"
#include "CinematicSpawner.h"

CLASS_DECLARATION( idTarget, idTarget_JKXCinematicSpawner )
EVENT( EV_Activate, idTarget_JKXCinematicSpawner::Event_Activate )
END_CLASS

void idTarget_JKXCinematicSpawner::Spawn( ) {
	spawned = false;
	if ( spawnArgs.GetBool( "jkx_combat_spawn" ) && JKXTargetExcludedOnSkill( spawnArgs ) ) {
		spawnArgs.Delete( "jkx_source_targetname" );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	if ( spawnArgs.GetBool( "jkx_combat_spawn" ) && spawnArgs.GetBool( "jkx_spawn_on_start" ) ) {
		PostEventMS( &EV_Activate, 50, this );
	}
}

void idTarget_JKXCinematicSpawner::Save( idSaveGame *savefile ) const {
	savefile->WriteBool( spawned );
}

void idTarget_JKXCinematicSpawner::Restore( idRestoreGame *savefile ) {
	savefile->ReadBool( spawned );
}

void idTarget_JKXCinematicSpawner::Event_Activate( idEntity *activator ) {
	if ( spawned || gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 ) {
		return;
	}
	const char *actorDef	= spawnArgs.GetString( "def_jkx_spawn_actor" );
	const char *alias		= spawnArgs.GetString( "jkx_spawn_actor_alias" );
	const char *callback	= spawnArgs.GetString( "jkx_spawn_function" );
	const bool	combatSpawn = spawnArgs.GetBool( "jkx_combat_spawn" );
	if ( actorDef[ 0 ] == '\0' || ( !combatSpawn && alias[ 0 ] == '\0' ) ) {
		gameLocal.Warning( "JKX actor spawner '%s' lacks an actor definition or required alias", GetName( ) );
		return;
	}
	if ( spawnArgs.GetBool( "jkx_spawn_patrol" ) && ( !combatSpawn || callback[ 0 ] == '\0' ) ) {
		gameLocal.Warning( "JKX patrol spawner '%s' requires a combat actor callback", GetName( ) );
		return;
	}
	const function_t *function = NULL;
	if ( callback[ 0 ] != '\0' ) {
		function = FindJKXTargetScript( callback, *this );
		if ( function == NULL ) {
			return;
		}
	}
	idDict args;
	args.Set( "classname", actorDef );
	if ( combatSpawn ) {
		args.Set( "name", va( "%s_actor", GetName( ) ) );
		args.Set( "q3_source_entity", spawnArgs.GetString( "q3_source_entity" ) );
		const idKeyValue *deathTarget = spawnArgs.FindKey( "jkx_source_death_target" );
		if ( deathTarget != NULL ) {
			args.Set( "jkx_source_death_target", deathTarget->GetValue( ) );
		}
	}
	if ( alias[ 0 ] != '\0' ) {
		args.Set( "jkx_source_script_targetname", alias );
		args.Set( "jkx_source_targetname", alias );
	}
	if ( !combatSpawn && alias[ 0 ] == '\0' ) {
		args.Set( "jkx_source_targetname", spawnArgs.GetString( "jkx_source_targetname" ) );
	}
	for ( int slot = 1; slot <= 16; ++slot ) {
		char key[ 24 ];
		idStr::snPrintf( key, sizeof( key ), "jkx_source_parm%d", slot );
		const idKeyValue *parameter = spawnArgs.FindKey( key );
		if ( parameter != NULL ) {
			args.Set( key, parameter->GetValue( ) );
		}
	}
	const char *useFunction = spawnArgs.GetString( "jkx_actor_use_function" );
	if ( useFunction[ 0 ] != '\0' ) {
		args.Set( "jkx_actor_use_function", useFunction );
	}
	const char *painFunction = spawnArgs.GetString( "jkx_actor_pain_function" );
	if ( painFunction[ 0 ] != '\0' ) {
		args.Set( "jkx_actor_pain_function", painFunction );
	}
	const char *angerFunction = spawnArgs.GetString( "jkx_anger_function" );
	if ( angerFunction[ 0 ] != '\0' ) {
		args.Set( "jkx_anger_function", angerFunction );
	}
	const char *deathFunction = spawnArgs.GetString( "jkx_death_function" );
	if ( deathFunction[ 0 ] != '\0' ) {
		args.Set( "jkx_death_function", deathFunction );
	}
	args.SetVector( "origin", GetPhysics( )->GetOrigin( ) );
	args.SetFloat( "angle", spawnArgs.GetFloat( "angle" ) );
	idEntity *actor = NULL;
	if ( !gameLocal.SpawnEntityDef( args, &actor ) || actor == NULL || !actor->IsType( idAI::Type ) ) {
		gameLocal.Warning( "JKX actor spawner '%s' cannot spawn '%s'", GetName( ), actorDef );
		if ( actor != NULL ) {
			actor->PostEventMS( &EV_Remove, 0 );
		}
		return;
	}
	spawned = true;
	// A one-shot spawner retires its dispatch alias. Cinematic actors inherit it above.
	spawnArgs.Delete( "jkx_source_targetname" );
	if ( function != NULL ) {
		StartJKXTargetScript( function, actor, callback, *this );
	}
}
