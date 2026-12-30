// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "Spawner.h"
#include "../../vehicle/Mount.h"
#include "../../sp/Spawn.h"
#include "../../jk3mp/vehicle/PilotTimeout.h"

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
	if ( !gameLocal.isMultiplayer && spawnArgs.GetBool( "spawn_on_start" ) ) {
		PostEventMS( &EV_CreateVehicle, 0 );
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
	if ( ( gameLocal.isMultiplayer && !gameLocal.isServer ) || !count || spawnArgs.GetBool( "spawning" ) ) {
		return;
	}
	const char	 *vehicle	 = spawnArgs.GetString( "def_vehicle" );
	const idDict *definition = gameLocal.FindEntityDefDict( vehicle, false );
	if ( !definition || idStr::Icmp( definition->GetString( "spawnclass" ), "jkxMount" ) ) {
		gameLocal.Warning( "Invalid vehicle '%s' on spawner %s", vehicle, GetName( ) );
		return;
	}
	const bool walker = definition->GetBool( "legacy_walker" ) && definition->GetBool( "autonomous" );
	if ( gameLocal.gameTitle != jkx::GAME_JK3 &&
		 !( walker && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK2SP ) ) {
		return;
	}

	idDict args;
	args.Set( "classname", vehicle );
	const bool	exhausted = count != -1 && count <= 1;
	const char *close	  = spawnArgs.GetString( "vehicle_close_target" );
	args.Set( "vehicle_death_target", exhausted && *close ? close : spawnArgs.GetString( "vehicle_death_target" ) );
	if ( spawnArgs.FindKey( "vehicle_no_vis_time" ) ) {
		args.SetInt( "vehicle_no_vis_time", spawnArgs.GetInt( "vehicle_no_vis_time" ) );
	}
	if ( !gameLocal.isMultiplayer ) {
		if ( walker && spawnArgs.FindKey( "health" ) ) {
			args.Set( "health", spawnArgs.GetString( "health" ) );
		}
		args.Set( "vehicle_spawn_function", spawnArgs.GetString( "vehicle_spawn_function" ) );
		args.Set( "vehicle_death_function", spawnArgs.GetString( "vehicle_death_function" ) );
		// GET returns the authored BSET strings, even if the linked
		// callbacks use a generated name on the spawned mount.
		const char *const names[] = { "scriptName_SET_SPAWNSCRIPT", "scriptName_SET_DEATHSCRIPT" };
		for ( const char *name : names ) {
			if ( spawnArgs.FindKey( name ) ) {
				args.Set( name, spawnArgs.GetString( name ) );
			}
		}
		for ( const idKeyValue *parm = spawnArgs.MatchPrefix( "source_parm" ); parm;
			  parm					 = spawnArgs.MatchPrefix( "source_parm", parm ) ) {
			args.Set( parm->GetKey( ), parm->GetValue( ) );
		}
	}
	if ( gameLocal.isMultiplayer ) {
		args.SetInt( "instance", GetInstance( ) );
		const char *keys[] = { "alliedTeam",   "vehicle_drop_time", "vehicle_damage", "vehicle_speed", "showhealth",
							   "teamowner",	   "npc_map_team",		"teamnodmg",	  "healingclass",  "healingrate",
							   "healingsound", "snd_healing",		"vehicle_droid" };
		for ( const char *key : keys ) {
			if ( spawnArgs.FindKey( key ) ) {
				args.Set( key, spawnArgs.GetString( key ) );
			}
		}
	}
	const int	 flags = spawnArgs.GetInt( "q3_spawnflags" );
	const idVec3 offset( 0, 0, 24 );
	idVec3		 origin = GetPhysics( )->GetOrigin( );
	// NPC_Spawn_Do rejects SAFE before spending a use. A repeatable
	// spawner keeps the authored position, including after a floor drop.
	if ( jkx::SafeSpawn( gameLocal.GameVariant( ), flags ) && jkx::SafeSpawnBlockedJK3( *this, origin + offset ) ) {
		return;
	}
	if ( flags & 16 ) {
		trace_t trace;
		idVec3	bottom = origin;
		bottom.z	   = -65536.0f;
		const idBounds hull( definition->GetVector( "mins" ), definition->GetVector( "maxs" ) );
		if ( gameLocal.TraceBounds( this, trace, origin, bottom, hull, MASK_MONSTERSOLID, this ) &&
			 trace.fraction > 0.0f ) {
			origin = trace.endpos;
		}
	}
	args.SetVector( "origin", origin );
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
	} else if ( exhausted && *spawnArgs.GetString( "vehicle_spawn_target" ) ) {
		// NPC_Spawn_Do fires the spawner's target only after its last successful allocation.
		ActivateNamedTargets( spawnArgs.GetString( "vehicle_spawn_target" ), GetName( ), this );
		return;
	}
	spawnArgs.Delete( "spawning" );
}

void jkxMount::CheckPilotTimeoutJK3( ) {
	const int elapsed = gameLocal.time - spawnArgs.GetInt( "vehiclePilotCheck" );
	idEntity *credit  = this;
	if ( gameLocal.isMultiplayer ) {
		idActor *pilot = GetPosition( 0 )->GetDriver( );
		if ( pilot && !spawnArgs.FindKey( "vehicleFirstPilot" ) ) {
			spawnArgs.SetInt( "vehicleFirstPilot", gameLocal.GetSpawnId( pilot ) );
		}
		idEntityPtr<idEntity> first;
		const bool			  hadPilot = spawnArgs.FindKey( "vehicleFirstPilot" ) != NULL;
		if ( hadPilot ) {
			first.SetSpawnId( spawnArgs.GetInt( "vehicleFirstPilot" ) );
		}
		idEntity   *previous = first.GetEntity( );
		const float distance =
			previous ? ( previous->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( ) ).Length( ) : 0.0f;
		const jkx::pilotTimeout_t action = jkx::PilotTimeoutJK3MP( pilot != NULL, hadPilot, previous != NULL, distance,
																   spawnArgs.GetFloat( "vehicle_speed" ), elapsed,
																   spawnArgs.GetInt( "vehicle_damage" ) );
		if ( action == jkx::pilotTimeout_t::WAIT ) {
			return;
		}
		if ( action == jkx::pilotTimeout_t::REFRESH ) {
			spawnArgs.SetInt( "vehiclePilotCheck", gameLocal.time );
			return;
		}
	} else {
		// Academy SP reuses the pilot timer for NO_VIS_DIE. It samples
		// visibility to the player at the deadline, even with a driver.
		const int interval = spawnArgs.GetInt( "vehicle_no_vis_time" );
		if ( elapsed <= ( interval ? interval : 10000 ) ) {
			return;
		}
		credit = gameLocal.GetLocalPlayer( );
		trace_t trace;
		if ( !credit || !gameLocal.TracePoint( this, trace, physicsObj.GetOrigin( ) + idVec3( 0, 0, 24 ),
											   credit->GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 ),
											   MASK_OPAQUE | CONTENTS_SOLID, this ) ) {
			spawnArgs.SetInt( "vehiclePilotCheck", gameLocal.time );
			return;
		}
	}
	Killed( credit, credit, 99999, vec3_origin, INVALID_JOINT );
}
