#include "../../../Game_local.h"
#include "../../../../framework/GameDirPolicy.h"
#include "../../../Projectile.h"
#include "../../../vehicle/VehicleStatic.h"
#include "CinematicSpawner.h"

CLASS_DECLARATION( idTarget, jkxCinematicSpawner )
EVENT( EV_Activate, jkxCinematicSpawner::Event_Activate )
END_CLASS

void jkxCinematicSpawner::Spawn( ) {
	spawned = false;
	if ( spawnArgs.GetBool( "combat_spawn" ) && TargetExcludedOnSkill( spawnArgs ) ) {
		spawnArgs.Delete( "source_targetname" );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	if ( spawnArgs.GetBool( "spawn_on_start" ) ) {
		// Map-spawned cinematic actors must register their aliases before the
		// player start can run its opening ICARUS affects on the first frame.
		const bool cast = gameLocal.CampaignTitle( ) == jkx::GAME_JK3 && !spawnArgs.GetBool( "combat_spawn" );
		PostEventMS( &EV_Activate, cast ? 0 : 50, this );
	}
}

void jkxCinematicSpawner::Save( idSaveGame *savefile ) const {
	savefile->WriteBool( spawned );
}

void jkxCinematicSpawner::Restore( idRestoreGame *savefile ) {
	savefile->ReadBool( spawned );
}

void jkxCinematicSpawner::Event_Activate( idEntity *activator ) {
	if ( spawned || gameLocal.world == NULL || gameLocal.isMultiplayer || gameLocal.gameTitle == jkx::TITLE_UNSET ) {
		return;
	}
	const char *actorDef	= spawnArgs.GetString( "def_spawn_actor" );
	const char *alias		= spawnArgs.GetString( "spawn_actor_alias" );
	const char *callback	= spawnArgs.GetString( "spawn_function" );
	const bool	combatSpawn = spawnArgs.GetBool( "combat_spawn" );
	if ( actorDef[ 0 ] == '\0' || ( !combatSpawn && alias[ 0 ] == '\0' ) ) {
		gameLocal.Warning( "JKX actor spawner '%s' lacks an actor definition or required alias", GetName( ) );
		return;
	}
	if ( spawnArgs.GetBool( "spawn_patrol" ) && ( !combatSpawn || callback[ 0 ] == '\0' ) ) {
		gameLocal.Warning( "JKX patrol spawner '%s' requires a combat actor callback", GetName( ) );
		return;
	}
	const function_t *function = NULL;
	if ( callback[ 0 ] != '\0' ) {
		function = FindTargetScript( callback, *this );
		if ( function == NULL ) {
			return;
		}
	}
	idDict		  args;
	const idDict *definition = gameLocal.FindEntityDefDict( actorDef, false );
	const int	  variants	 = definition != NULL ? definition->GetInt( "spawn_variants" ) : 0;
	if ( variants > 0 ) {
		args.Set( "classname", va( "%s_%d", actorDef, gameLocal.random.RandomInt( variants ) + 1 ) );
	} else {
		args.Set( "classname", actorDef );
	}
	const char *const behaviorKeys[] = { "awakescript", "lostenemyscript", "fleescript", "paintarget",
										 "source_target3" };
	for ( int i = 0; i < sizeof( behaviorKeys ) / sizeof( behaviorKeys[ 0 ] ); ++i ) {
		const idKeyValue *key = spawnArgs.FindKey( behaviorKeys[ i ] );
		if ( key ) {
			args.Set( behaviorKeys[ i ], key->GetValue( ) );
		}
	}
	if ( combatSpawn ) {
		args.Set( "name", va( "%s_actor", GetName( ) ) );
		args.Set( "q3_source_entity", spawnArgs.GetString( "q3_source_entity" ) );
		const idKeyValue *deathTarget = spawnArgs.FindKey( "source_death_target" );
		if ( deathTarget != NULL ) {
			args.Set( "source_death_target", deathTarget->GetValue( ) );
		}
	}
	if ( alias[ 0 ] != '\0' ) {
		args.Set( "source_script_targetname", alias );
		args.Set( "source_targetname", alias );
	}
	if ( !combatSpawn && alias[ 0 ] == '\0' ) {
		args.Set( "source_targetname", spawnArgs.GetString( "source_targetname" ) );
	}
	for ( int slot = 1; slot <= 16; ++slot ) {
		char key[ 24 ];
		idStr::snPrintf( key, sizeof( key ), "source_parm%d", slot );
		const idKeyValue *parameter = spawnArgs.FindKey( key );
		if ( parameter != NULL ) {
			args.Set( key, parameter->GetValue( ) );
		}
	}
	const char *useFunction = spawnArgs.GetString( "actor_use_function" );
	if ( useFunction[ 0 ] != '\0' ) {
		args.Set( "actor_use_function", useFunction );
	}
	const char *painFunction = spawnArgs.GetString( "actor_pain_function" );
	if ( painFunction[ 0 ] != '\0' ) {
		args.Set( "actor_pain_function", painFunction );
	}
	const char *angerFunction = spawnArgs.GetString( "anger_function" );
	if ( angerFunction[ 0 ] != '\0' ) {
		args.Set( "anger_function", angerFunction );
	}
	const char *deathFunction = spawnArgs.GetString( "death_function" );
	if ( deathFunction[ 0 ] != '\0' ) {
		args.Set( "death_function", deathFunction );
	}
	idVec3	 feet = GetPhysics( )->GetOrigin( );
	idVec3	 source;
	idBounds hull;
	// NPC_Begin / G_CheckInSolid sweeps the upper hull down to the authored feet.
	// Q4 binds its actor origin at the feet rather than at the source waist.
	if ( spawnArgs.GetBool( "check_spawn_floor" ) && definition != NULL &&
		 spawnArgs.GetVector( "source_origin", NULL, source ) && definition->GetVector( "mins", NULL, hull[ 0 ] ) &&
		 definition->GetVector( "maxs", NULL, hull[ 1 ] ) ) {
		const float drop = source.z - feet.z;
		if ( drop > 0.0f && hull[ 1 ].z > drop ) {
			hull[ 0 ].z = 0.0f;
			hull[ 1 ].z -= drop;
			trace_t trace;
			if ( gameLocal.TraceBounds( this, trace, source, feet, hull, MASK_MONSTERSOLID, this ) &&
				 trace.fraction > 0.0f ) {
				feet = trace.endpos;
			}
		}
	}
	args.SetVector( "origin", feet );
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
	spawnArgs.Delete( "source_targetname" );
	if ( function != NULL ) {
		RunTargetScript( function, actor, callback, *this );
	}
}
