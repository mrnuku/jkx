// Copyright (C) 2026 JKX
#include "Spotlight.h"

static bool SpotlightEnemyJK3( jkxNPC &observer, idEntity *entity ) {
	return entity && entity != &observer && entity->IsType( idActor::Type ) && !entity->fl.notarget &&
		   entity->health > 0 && !entity->IsHidden( ) && entity->GetInstance( ) == observer.GetInstance( ) &&
		   ActorSideSP( *static_cast<idActor *>( entity ) ) == EnemySideSP( observer );
}

// NPC_BSST_Patrol tries the shoulder beam first. A blocked beam shortens
// the whole search box, even when the blocker isn't a valid opponent.
bool jkxNPC::CheckEnemiesInSpotlightJK3( ) {
	idVec3 eyes;
	idVec3 forward = viewAxis[ 0 ];
	jk2::ActorSightPose( *this, eyes, &forward, true );
	trace_t trace;
	gameLocal.TraceBounds( this, trace, eyes, eyes + forward * combat.visRange, idBounds( vec3_origin ).Expand( 2.0f ),
						   MASK_OPAQUE | CONTENTS_BODY | CONTENTS_CORPSE, this );
	// NPC_BSST_Patrol publishes the trace for CG_Player even when a script suppresses acquisition.
	const float length = trace.fraction * combat.visRange;
	spawnArgs.SetFloat( "spotlightDistance", length );
	if ( !spawnArgs.GetBool( "look_for_enemies", "1" ) ) {
		return false;
	}
	idEntity *hit = trace.fraction < 1.0f ? gameLocal.GetTraceEntity( trace ) : NULL;
	if ( SpotlightEnemyJK3( *this, hit ) && IsAllowedTarget( hit ) ) {
		return NoticeEnemy( *static_cast<idActor *>( hit ), DecisionDelay( 500, 2500 ) );
	}

	const float	   vertical	  = spawnArgs.GetFloat( "vfov", "60" );
	const float	   horizontal = HorizontalSightSP( spawnArgs );
	const idAngles facing	  = forward.ToAngles( );
	idEntity	  *entities[ MAX_GENTITIES ];
	const int	   count =
		gameLocal.EntitiesTouchingBounds( this, idBounds( eyes ).Expand( length ), MASK_ALL, entities, MAX_GENTITIES );
	idActor *suspect = NULL;
	float	 nearest = idMath::INFINITY;
	for ( int i = 0; i < count; ++i ) {
		idEntity *entity = entities[ i ];
		if ( !SpotlightEnemyJK3( *this, entity ) || !IsAllowedTarget( entity ) ) {
			continue;
		}
		idActor		  &actor	   = *static_cast<idActor *>( entity );
		const idVec3   delta	   = actor.GetPhysics( )->GetOrigin( ) - eyes;
		const idAngles aim		   = delta.ToAngles( );
		const float	   yaw		   = idMath::Fabs( idMath::AngleDelta( aim.yaw, facing.yaw ) );
		const float	   pitch	   = idMath::Fabs( idMath::AngleDelta( aim.pitch, facing.pitch ) );
		const float	   distance	   = delta.LengthSqr( );
		const bool	   illuminated = jkx::InSpotlight( distance, length, yaw, pitch, horizontal, vertical );
		if ( !illuminated && !jkx::SpotlightSuspect( yaw, pitch, vertical, distance, nearest ) ) {
			continue;
		}
		if ( !TargetVisibleSP( actor, false ) ) {
			continue;
		}
		// First direct contact wins. Only peripheral suspects compete by distance.
		if ( illuminated ) {
			return NoticeEnemy( actor, DecisionDelay( 500, 2500 ) );
		}
		suspect = &actor;
		nearest = distance;
	}
	if ( suspect && gameLocal.random.RandomFloat( ) * combat.visRange * combat.visRange > nearest ) {
		if ( jkx::TimerDone( spawnArgs, "enemyLastVisible", gameLocal.time ) ) {
			spawnArgs.SetInt( "enemyLastVisible", gameLocal.time + DecisionDelay( 4500, 8500 ) );
			PlayCombatVoice( "sight" );
			TurnToward( suspect->GetPhysics( )->GetOrigin( ) );
		} else if ( spawnArgs.GetInt( "enemyLastVisible" ) <= gameLocal.time + 500 &&
					!jk2::RandomInteger( gameLocal.random, 3 ) ) {
			spawnArgs.SetInt( "interrogating", gameLocal.time + DecisionDelay( 2000, 4000 ) );
			PlayCombatVoice( "suspicious" );
			TurnToward( suspect->GetPhysics( )->GetOrigin( ) );
		}
	}
	return false;
}
