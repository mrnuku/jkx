#include "../../Game_local.h"
#include "Spawner.h"

static const idEventDef EV_CreateVehicle( "<createVehicleJK3MP>" );

CLASS_DECLARATION( idEntity, jkxVehicleSpawner )
EVENT( EV_Activate, jkxVehicleSpawner::Event_Activate )
EVENT( EV_CreateVehicle, jkxVehicleSpawner::Event_Create )
END_CLASS

void jkxVehicleSpawner::Spawn( ) {
	// G_VehicleSpawn treats an omitted or zero count as a single use.
	// Normalize once so a spent spawner cannot reset on another activation.
	if ( !spawnArgs.GetInt( "count" ) ) {
		spawnArgs.SetInt( "count", 1 );
	}
	if ( gameLocal.isMultiplayer ) {
		GetPhysics( )->SetContents( 0 );
		if ( !gameLocal.isServer || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ) {
			PostEventMS( &EV_Remove, 0 );
		} else if ( spawnArgs.GetBool( "spawn_on_start" ) ) {
			PostEventMS( &EV_CreateVehicle, Max( 0, spawnArgs.GetInt( "vehicle_delay" ) ) );
		}
	}
}

void jkxVehicleSpawner::Event_Activate( idEntity *activator ) {
	if ( gameLocal.isMultiplayer ) {
		if ( !gameLocal.isServer || !*spawnArgs.GetString( "source_targetname" ) ) {
			return;
		}
		// Academy MP NPC_VehicleSpawnUse replaces nextthink on repeated
		// uses. SP calls G_VehicleSpawn directly, even on a delayed entity.
		const int delay = spawnArgs.GetInt( "vehicle_delay" );
		if ( delay > 0 ) {
			CancelEvents( &EV_CreateVehicle );
			PostEventMS( &EV_CreateVehicle, delay );
			return;
		}
	}
	Event_Create( );
}

void jkxVehicleSpawner::Event_Create( ) {
	const int count = spawnArgs.GetInt( "count" );
	if ( gameLocal.gameTitle != jkx::GAME_JK3 || ( gameLocal.isMultiplayer && !gameLocal.isServer ) || !count ||
		 spawnArgs.GetBool( "spawning" ) ) {
		return;
	}
	const char	 *vehicle	 = spawnArgs.GetString( "def_vehicle" );
	const idDict *definition = gameLocal.FindEntityDefDict( vehicle, false );
	if ( !definition || idStr::Icmp( definition->GetString( "spawnclass" ), "jkxMount" ) ) {
		gameLocal.Warning( "Invalid vehicle '%s' on spawner %s", vehicle, GetName( ) );
		return;
	}

	idDict args;
	args.Set( "classname", vehicle );
	if ( gameLocal.isMultiplayer ) {
		args.SetInt( "instance", GetInstance( ) );
		const char *keys[] = { "alliedTeam",   "vehicle_death_target", "vehicle_damage", "vehicle_speed", "showhealth",
							   "teamowner",	   "npc_map_team",		   "teamnodmg",		 "healingclass",  "healingrate",
							   "healingsound", "snd_healing",		   "vehicle_droid" };
		for ( const char *key : keys ) {
			if ( spawnArgs.FindKey( key ) ) {
				args.Set( key, spawnArgs.GetString( key ) );
			}
		}
	}
	args.SetVector( "origin", GetPhysics( )->GetOrigin( ) );
	args.SetFloat( "angle", spawnArgs.GetFloat( "angle" ) );
	args.SetInt( "q3_spawnflags", spawnArgs.GetInt( "q3_spawnflags" ) );
	if ( spawnArgs.FindKey( "veh_armor" ) ) {
		args.Set( "veh_armor", spawnArgs.GetString( "veh_armor" ) );
	}
	const char *alias = spawnArgs.GetString( "spawn_actor_alias" );
	if ( *alias ) {
		args.Set( "source_targetname", alias );
		args.Set( "source_script_targetname", alias );
	}

	// NPC_Spawn_Do spends the use before allocation. Reserve it across
	// synchronous spawn callbacks, including on unlimited spawners.
	spawnArgs.SetBool( "spawning", true );
	if ( count != -1 ) {
		spawnArgs.SetInt( "count", count > 1 ? count - 1 : 0 );
		if ( count <= 1 ) {
			PostEventMS( &EV_Remove, 0 );
		}
	}
	if ( !gameLocal.SpawnEntityDef( args ) ) {
		gameLocal.Warning( "Failed to spawn vehicle '%s' from %s", args.GetString( "classname" ), GetName( ) );
	}
	spawnArgs.Delete( "spawning" );
}
