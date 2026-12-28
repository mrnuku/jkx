// Copyright (C) 2026 JKX
#pragma once

#include "DoorPolicy.h"

namespace jkx {

inline bool ForceStatic( const idEntity &entity, bool pull ) {
	return !entity.IsHidden( ) && !entity.IsUseInactive( ) &&
		   !idStr::Icmp( entity.spawnArgs.GetString( "source_classname" ), "func_static" ) &&
		   ( entity.spawnArgs.GetInt( "source_spawnflags" ) & ( pull ? 2 : 1 ) );
}

inline bool ForceDoorVisible( idActor &actor, const idDoor &door, const idVec3 &start, const idVec3 &center ) {
	trace_t trace;
	gameLocal.TracePoint( &actor, trace, start, center, MASK_SHOT_BOUNDINGBOX, &actor );
	return trace.fraction == 1.0f || trace.c.entityNum == door.entityNumber;
}

// Even a wide throw cone requires direct aim to operate a door. The two
// arena games first gather from the waist, then retest the selected leaf.
inline bool ForceDoor( idActor &actor, const idVec3 &origin, const idVec3 &eye, const idVec3 &forward, float range,
					   float cone, bool pull, int rank, idEntity *aimed = NULL ) {
	const bool	  multiplayer = gameLocal.isMultiplayer;
	const bool	  outcastMP	  = multiplayer && actor.GetGameTitle( ) == GAME_JK2;
	const idVec3 &start		  = outcastMP ? origin : eye;
	trace_t		  trace;
	if ( gameLocal.Contents( &actor, start, NULL, mat3_identity, MASK_SHOT_BOUNDINGBOX, &actor ) ) {
		return false;
	}
	gameLocal.TracePoint( &actor, trace, start, start + forward * range, MASK_SHOT_BOUNDINGBOX, &actor );
	idEntity *hit = gameLocal.GetTraceEntity( trace );
	if ( trace.fraction >= 1.0f || !hit || !hit->IsType( idDoor::Type ) || hit->IsHidden( ) ||
		 hit->GetInstance( ) != actor.GetInstance( ) || hit->IsUseInactive( ) ||
		 ( !( hit->spawnArgs.GetInt( "source_spawnflags" ) & 2 ) && !hit->spawnArgs.GetBool( "force_activate" ) ) ) {
		return false;
	}
	idDoor		   &door	  = *static_cast<idDoor *>( hit );
	const bool		first	  = door.GetMoverState( ) == MOVER_POS1;
	const idBounds &bounds	  = door.GetPhysics( )->GetAbsBounds( );
	const idVec3	center	  = bounds.GetCenter( );
	idVec3			direction = center - origin;
	direction.Normalize( );
	if ( !DoorForceCandidate( first || door.GetMoverState( ) == MOVER_POS2, bounds.ShortestDistance( origin ), range,
							  direction * forward, cone ) ) {
		return false;
	}
	if ( multiplayer ) {
		if ( rank == 1 ) {
			gameLocal.TracePoint( &actor, trace, eye, eye + forward * ( range * 0.5f ), MASK_PLAYERSOLID, &actor );
			if ( trace.fraction >= 1.0f || trace.c.entityNum != door.entityNumber ) {
				return false;
			}
		}
		if ( !ForceDoorVisible( actor, door, origin, center ) &&
			 ( outcastMP || !ForceDoorVisible( actor, door, eye, center ) ) ) {
			return false;
		}
	} else {
		if ( cone >= 1.0f && aimed != hit ) {
			return false;
		}
		// Academy already identified the forward brush. Outcast only skips
		// the center visibility test for a narrow, directly aimed cast.
		if ( actor.GetGameTitle( ) == GAME_JK2 && cone < 1.0f ) {
			gameLocal.TracePoint( &actor, trace, eye, center, MASK_OPAQUE | CONTENTS_SOLID, &actor );
			if ( trace.fraction < 1.0f && gameLocal.GetTraceEntity( trace ) != hit ) {
				return false;
			}
		}
	}
	idVec3 pos1;
	idVec3 pos2;
	door.GetBinaryEndpoints( pos1, pos2 );
	// Raven's SP and Academy MP compensate for the current displacement
	// of zero-origin brushes. Outcast MP adds both offsets unconditionally.
	if ( outcastMP || door.spawnArgs.GetVector( "origin" ) == vec3_origin ) {
		const idVec3 offset = outcastMP ? center : center - ( first ? pos1 : pos2 );
		pos1 += offset;
		pos2 += offset;
	}
	if ( !DoorForceDirection( first, pull, ( pos1 - start ).Length( ), ( pos2 - start ).Length( ) ) ) {
		return false;
	}
	door.ProcessEvent( &EV_Activate, &actor );
	return true;
}
}
