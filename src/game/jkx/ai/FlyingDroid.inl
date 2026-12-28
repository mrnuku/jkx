// Copyright (C) 2026 JKX
#pragma once

#include "ProbeFlight.h"
#include "FlyingDroid.h"
#include "../gamesys/Timer.h"
#include "../OutcastRandom.h"

namespace jkx {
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
