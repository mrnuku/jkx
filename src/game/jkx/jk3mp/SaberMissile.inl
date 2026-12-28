// Copyright (C) 2026 JKX
#include "SaberMissileScan.h"

namespace jkx {
idProjectile *IncomingMissileJK3MP( idActor &player, float yaw ) {
	const mpGameState_t state =
		gameLocal.mpGame.GetGameState( ) ? gameLocal.mpGame.GetGameState( )->GetMPGameState( ) : INACTIVE;
	if ( state == INACTIVE || state == GAMEREVIEW || state == NEXTGAME ) {
		return NULL;
	}
	const idVec3 origin	   = OutcastActorOrigin( player );
	const idVec3 forward   = idAngles( 0, yaw, 0 ).ToForward( );
	idVec3		 top	   = origin;
	top.z				   = player.GetPhysics( )->GetAbsBounds( )[ 1 ].z - 4.0f;
	const float	  radius   = 256.0f;
	float		  closest  = radius;
	idProjectile *incoming = NULL;
	for ( idEntity *ent = gameLocal.activeEntities.Next( ); ent; ent = ent->activeNode.Next( ) ) {
		if ( !ent->IsType( idProjectile::Type ) || ent->IsHidden( ) || ent->GetInstance( ) != player.GetInstance( ) ) {
			continue;
		}
		idProjectile &missile = *static_cast<idProjectile *>( ent );
		if ( !MissileCandidateJK3MP( missile.GetOwner( ) == &player, missile.IsMovingMissile( ),
									 missile.IsType( jkxThermalProjectile::Type ),
									 missile.spawnArgs.GetString( "def_splash_damage" )[ 0 ] != 0 ) ) {
			continue;
		}
		const idPhysics &physics   = *missile.GetPhysics( );
		const idVec3	 position  = physics.GetOrigin( );
		idVec3			 direction = position - origin;
		const float		 distance  = direction.Normalize( );
		idVec3			 velocity  = physics.GetLinearVelocity( );
		velocity.Normalize( );
		if ( !IncomingBolt( distance, closest, direction * forward, direction * velocity ) ) {
			continue;
		}
		// If the direct trace is blocked, the missile can still reach
		// the defender along its actual flight path.
		trace_t trace;
		gameLocal.TraceBounds( &player, trace, position, top, physics.GetBounds( ), physics.GetClipMask( ), ent );
		if ( trace.fraction < 1.0f && trace.c.entityNum != player.entityNumber ) {
			gameLocal.TraceBounds( &player, trace, position, position + velocity * radius, physics.GetBounds( ),
								   physics.GetClipMask( ), ent );
			if ( trace.fraction < 1.0f && trace.c.entityNum != player.entityNumber ) {
				continue;
			}
		}
		closest	 = distance;
		incoming = &missile;
	}
	return incoming;
}
} // namespace jkx
