#include "../../Game_local.h"
#include "Spawner.h"

CLASS_DECLARATION( idEntity, jkxVehicleSpawner )
EVENT( EV_Activate, jkxVehicleSpawner::Event_Activate )
END_CLASS

void jkxVehicleSpawner::Spawn( ) {
	// G_VehicleSpawn treats an omitted or zero count as a single use.
	// Normalize once so a spent spawner cannot reset on another activation.
	if ( !spawnArgs.GetInt( "count" ) ) {
		spawnArgs.SetInt( "count", 1 );
	}
}

void jkxVehicleSpawner::Event_Activate( idEntity *activator ) {
	const int count = spawnArgs.GetInt( "count" );
	if ( gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3SP || !count || spawnArgs.GetBool( "spawning" ) ) {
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
