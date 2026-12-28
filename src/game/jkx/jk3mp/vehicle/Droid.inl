// Copyright (C) 2026 JKX
#include "../../weapon/SaberWristFrame.h"

// NPC_Begin accepts an explicit model2 in preference to the .veh droidNPC.
// The campaign reads the tag but never creates a droid unit.
void jkxMount::SpawnDroidJK3MP( ) {
	const char *type = spawnArgs.GetString( "vehicle_droid" );
	if ( !*type ) {
		type = spawnArgs.GetString( "veh_droidNPC" );
	}
	if ( !*type ) {
		return;
	}
	if ( !idStr::Icmp( type, "random" ) || !idStr::Icmp( type, "default" ) ) {
		type = gameLocal.random.RandomInt( 2 ) ? "r2d2" : "r5d2";
	}
	const idStr	  name		 = va( "jk3_arena_npc_%s", type );
	const idDict *definition = gameLocal.FindEntityDefDict( name, false );
	if ( !definition || idStr::Icmp( definition->GetString( "spawnclass" ), "jkxNPC" ) ) {
		gameLocal.Warning( "Missing arena droid %s for %s", name.c_str( ), GetName( ) );
		return;
	}
	idDict args;
	args.Set( "classname", name );
	args.SetInt( "instance", GetInstance( ) );
	args.SetInt( "vehicleDroidOwner", gameLocal.GetSpawnId( this ) );
	args.SetBool( "undying", true );
	args.SetVector( "origin", physicsObj.GetOrigin( ) );
	args.SetFloat( "angle", viewAngles.yaw );
	idEntity *unit = NULL;
	if ( gameLocal.SpawnEntityDef( args, &unit ) && unit ) {
		spawnArgs.SetInt( "vehicleDroid", gameLocal.GetSpawnId( unit ) );
	}
}

void jkxMount::ReleaseDroidJK3MP( bool kill, bool vulnerableOnly, idEntity *credit ) {
	idEntityPtr<jkxNPC> unit;
	unit.SetSpawnId( spawnArgs.GetInt( "vehicleDroid" ) );
	if ( !vulnerableOnly ) {
		spawnArgs.Delete( "vehicleDroid" );
	}
	if ( !unit.GetEntity( ) || unit->spawnArgs.GetInt( "vehicleDroidOwner" ) != gameLocal.GetSpawnId( this ) ) {
		return;
	}
	unit->ReleaseVehicleDroidJK3MP( vulnerableOnly );
	if ( kill && unit->health > 0 ) {
		unit->StopSound( SND_CHANNEL_VOICE, false );
		idEntity *killer = credit ? credit : gameLocal.world;
		unit->Damage( killer, killer, vec3_origin, "damage_mount_suicide", 1.0f, INVALID_JOINT );
	}
}

// The shared vehicle movement code samples yaw only and faces -Y. The
// client follows the complete posed ship and faces +X with roll from -Y.
bool jkxMount::DroidPoseJK3MP( bool render, idVec3 &origin, idAngles &angles ) {
	idVec3 points[ 3 ];
	idVec3 axes[ 3 ];
	if ( !TagPoint( "droidunit", points[ 2 ] ) || !TagPoint( "droidunitVertex0", points[ 0 ] ) ||
		 !TagPoint( "droidunitVertex1", points[ 1 ] ) || !jkx::SaberWristBasis( points, axes ) ) {
		return false;
	}
	const idMat3 axis  = render ? renderEntity.axis : idAngles( 0, viewAngles.yaw, 0 ).ToMat3( );
	origin			   = ( render ? renderEntity.origin : physicsObj.GetOrigin( ) ) + points[ 2 ] * axis;
	const idVec3 right = -axes[ 1 ] * axis;
	angles			   = right.ToAngles( );
	if ( render ) {
		const float roll = angles.pitch;
		angles			 = ( axes[ 0 ] * axis ).ToAngles( );
		angles.roll		 = roll;
	}
	return true;
}
