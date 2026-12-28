// Copyright (C) 2026 JKX
#pragma once

#include "../../Projectile.h"
#include "NPC.h"
#include "ProbeFlight.h"
#include "FlyingDroid.h"
#include "../gamesys/Timer.h"
#include "../OutcastRandom.h"

namespace jkx {
bool DroidFlightOrderSP( const idDict &args );
float StrafeDroid( idActor &actor, const idVec3 &left, idVec3 &velocity, const char *deadline, float lateral = 256.0f,
				   float lift = 32.0f );

inline bool LaunchDroidBolt( idActor &owner, const char *projectile, const idVec3 &muzzle, const idVec3 &direction ) {
	const idDict *definition = gameLocal.FindEntityDefDict( projectile, false );
	idEntity	 *entity	 = NULL;
	if ( definition == NULL || !gameLocal.SpawnEntityDef( *definition, &entity ) || entity == NULL ||
		 !entity->IsType( idProjectile::Type ) ) {
		if ( entity != NULL ) {
			entity->PostEventMS( &EV_Remove, 0 );
		}
		return false;
	}
	idProjectile *bolt = static_cast<idProjectile *>( entity );
	bolt->Create( &owner, muzzle, direction );
	bolt->Launch( muzzle, direction, vec3_origin );
	return true;
}

inline int FlyingSkill( ) {
	return gameLocal.isMultiplayer ? cvarSystem->GetCVarInteger( "g_npcspskill" )
								   : idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
}

inline void HoverDroid( idActor &actor, idEntity *goal, idEntity *target, bool sentry ) {
	idVec3		velocity = actor.GetPhysics( )->GetLinearVelocity( );
	const float z		 = actor.GetPhysics( )->GetOrigin( ).z;
	velocity.x			 = ProbeDecay( velocity.x );
	velocity.y			 = ProbeDecay( velocity.y );
	idEntityPtr<idEntity> previous;
	if ( !target && !goal && previous.SetSpawnId( actor.spawnArgs.GetInt( "lastGoalEntity" ) ) ) {
		goal = previous.GetEntity( );
	}
	if ( target ) {
		velocity.z = ProbeCombatHeight( velocity.z, target->GetPhysics( )->GetAbsBounds( )[ 1 ].z - z, sentry ? 24 : 16,
										sentry ? 8 : 2 );
	} else {
		velocity.z =
			goal ? ProbeGoalDecay( velocity.z, goal->GetPhysics( )->GetOrigin( ).z - z ) : ProbeDecay( velocity.z );
	}
	actor.GetPhysics( )->SetLinearVelocity( velocity );
}

inline bool FlyingRoute( jkxNPC &actor, idEntity &target, idVec3 &direction ) {
	if ( !gameLocal.isMultiplayer ) {
		return actor.FlightRouteJK2( target, direction );
	}
	const bool routed = actor.FlightRouteJK3MP( target, direction );
	if ( routed ) {
		actor.spawnArgs.SetFloat( "lastPathYaw", direction.ToYaw( ) );
	}
	return routed;
}
} // namespace jkx

inline void jkxNPC::AdjustDroidFlight( idVec3 &velocity ) {
	if ( gameLocal.isMultiplayer || health <= 0 || aifl.scripted || !jkx::DroidFlightOrderSP( spawnArgs ) ||
		 ForcedMarch( ) || move.moveCommand == MOVE_SLIDE_TO_POSITION ) {
		idAI::AdjustFlySpeed( velocity );
		return;
	}
	if ( move.fl.moving && move.goalEntity ) {
		idAI::AdjustFlySpeed( velocity );
		velocity.z =
			jkx::FlightStepHeight( physicsObj.GetLinearVelocity( ).z, move.seekPos.z - physicsObj.GetOrigin( ).z );
	} else {
		// The decision tick already applied friction and hover. Keep that command until the next one.
		velocity = physicsObj.GetLinearVelocity( );
	}
}
