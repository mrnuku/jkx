// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../../Projectile.h"
#include "../../ai/AI_Manager.h"
#include "../../../aas/AASFile.h"
#include "Seeker.h"
#include "../OutcastRandom.h"
#include "../gamesys/Timer.h"
#include "../jk3mp/ai/Perception.h"
#include "NPC.h"
#include "../weapon/SaberBlade.h"

static idVec3 SeekerOrigin( idEntity &self ) {
	return self.IsType( idActor::Type ) ? jkx::OutcastActorOrigin( static_cast<idActor &>( self ) )
										: self.GetPhysics( )->GetOrigin( );
}

bool jkx::SeekerVisible( idEntity &self, idActor &actor ) {
	// G_ClearLOS checks chest, then head, and allows three glass panes.
	const idVec3 spots[] = { jkx::OutcastActorOrigin( actor ), jk2::ActorHeadSpot( actor ) };
	for ( const idVec3 &spot : spots ) {
		idVec3			start  = SeekerOrigin( self );
		const idEntity *ignore = &self;
		for ( int pane = 0; pane <= 3; ++pane ) {
			trace_t trace;
			gameLocal.TracePoint( &self, trace, start, spot, MASK_OPAQUE, ignore );
			if ( trace.fraction == 1 || trace.c.entityNum == actor.entityNumber ) {
				return true;
			}
			ignore = gameLocal.GetTraceEntity( trace );
			if ( !ignore || ( !ignore->spawnArgs.GetBool( "breakable_glass" ) &&
							  idStr::Icmp( ignore->spawnArgs.GetString( "classname" ), "glass_pane" ) ) ) {
				break;
			}
			start = trace.endpos;
		}
	}
	return false;
}

idActor *jkx::AcquireSeekerEnemy( idEntity &self ) {
	float		 bestDistance = jkx::SEEKER_BEST_DISTANCE;
	idActor		*best		  = NULL;
	const idVec3 origin		  = SeekerOrigin( self );
	// Raven passes unshifted +/-1024 to EntitiesInBox. Preserve JKX's
	// drone-centered search on levels far from world zero.
	const idBounds box = idBounds( origin ).Expand( jkx::SEEKER_RADIUS );
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
		if ( ent == &self || ent->health <= 0 || ent->IsHidden( ) || ent->GetInstance( ) != self.GetInstance( ) ||
			 !box.IntersectsBounds( ent->GetPhysics( )->GetAbsBounds( ) ) ) {
			continue;
		}
		const bool playing = ent->IsType( idPlayer::Type ) && !static_cast<idPlayer *>( ent )->spectating &&
							 !static_cast<idPlayer *>( ent )->noclip;
		if ( !SeekerScansActor( gameLocal.isMultiplayer, ent->IsType( jkxNPC::Type ), playing ) ) {
			continue;
		}
		idActor	   *actor	 = static_cast<idActor *>( ent );
		const float distance = origin.Dist2XY( OutcastActorOrigin( *actor ) );
		const int	own		 = self.IsType( idActor::Type ) ? static_cast<idActor &>( self ).team : AITEAM_MARINE;
		const bool	friendly =
			gameLocal.isMultiplayer ? ArenaNPCSide( self ) == ArenaNPCSide( *actor ) : actor->team == own;
		const bool neutral =
			gameLocal.isMultiplayer ? ArenaNPCSide( *actor ) == npcTeamMP_t::Neutral : actor->team == AITEAM_NEUTRAL;
		if ( SeekerCandidate( friendly, neutral, distance, bestDistance ) && SeekerVisible( self, *actor ) ) {
			best		 = actor;
			bestDistance = distance;
		}
	}
	return best;
}

void jkx::StrafeSeeker( idEntity &self, idActor *target, const idMat3 &view, idVec3 &velocity ) {
	const bool	 local	= gameLocal.random.RandomFloat( ) > 0.7f || !target;
	const idVec3 origin = SeekerOrigin( self );
	const float	 side	= gameLocal.random.RandomInt( 2 ) ? -1.0f : 1.0f;
	idMat3		 axis	= view;
	idVec3		 goal	= origin;
	if ( !local ) {
		idVec3 eyes;
		idVec3 forward = target->viewAxis[ 0 ];
		jk2::ActorSightPose( *target, eyes, &forward, false );
		axis = forward.ToAngles( ).ToMat3( );
		goal = jkx::OutcastActorOrigin( *target ) + axis[ 0 ] * ( gameLocal.random.CRandomFloat( ) * 25 );
	}
	const idVec3 lateral = axis[ 1 ] * -side;
	trace_t		 trace;
	gameLocal.TracePoint( &self, trace, origin, goal + lateral * 200, MASK_SOLID, &self );
	if ( !jkx::SeekerStrafe( trace.fraction ) ) {
		return;
	}
	idVec3 impulse = local ? lateral * 100 : trace.endpos - origin;
	impulse.z	   = impulse.z * ( local ? 1.0f : 0.25f ) + 32;
	velocity += impulse;
	self.StartSound( "snd_hiss", SND_CHANNEL_BODY, 0, gameLocal.isMultiplayer, NULL );
	self.spawnArgs.SetInt( "standTime", gameLocal.time + ( local ? 1000 : 2500 ) + gameLocal.random.RandomInt( 500 ) );
}

void jkx::MaintainSeekerHeight( idEntity &self, idActor *target, idVec3 &velocity ) {
	idDict &args = self.spawnArgs;
	if ( target && TimerDone( args, "heightChange", gameLocal.time ) ) {
		args.SetInt( "heightChange", gameLocal.time + 1000 + jk2::RandomInteger( gameLocal.random, 2001 ) );
		const float z		= jkx::OutcastActorOrigin( *target ).z;
		const float height	= target->GetPhysics( )->GetAbsBounds( )[ 1 ].z - z;
		const float desired = z + jk2::RandomFloat( gameLocal.random, height * 0.5f, height + 8.0f );
		velocity.z			= jkx::SeekerHeight( velocity.z, desired - SeekerOrigin( self ).z );
	} else if ( !target ) {
		velocity.z *= 0.7f;
		if ( idMath::Fabs( velocity.z ) < 2 ) {
			velocity.z = 0;
		}
	}
	for ( int i = 0; i < 2; ++i ) {
		velocity[ i ] *= 0.7f;
		if ( idMath::Fabs( velocity[ i ] ) < 1 ) {
			velocity[ i ] = 0;
		}
	}
}

bool jkx::FireSeeker( idEntity &self, idActor &target, idEntity *credit ) {
	const idVec3 origin = SeekerOrigin( self );
	idVec3		 dir	= jk2::ActorHeadSpot( target ) - origin;
	if ( !dir.Normalize( ) ) {
		return false;
	}
	// Raven offsets the projectile to clear the drone hull. The muzzle
	// effect still belongs at the drone origin.
	const idVec3 muzzle = origin + dir * 15;
	idEntity	*entity =
		gameLocal.SpawnEntityDef( self.spawnArgs.GetString( "def_seeker_bolt", "academy_seeker_projectile" ), NULL );
	if ( !entity || !entity->IsType( idProjectile::Type ) ) {
		return false;
	}
	idProjectile *shot = static_cast<idProjectile *>( entity );
	shot->SetInstance( self.GetInstance( ) );
	shot->Create( credit ? credit : &self, muzzle, dir, credit ? &self : NULL );
	shot->Launch( muzzle, dir, vec3_origin );
	if ( *self.spawnArgs.GetString( "fx_muzzle" ) ) {
		gameLocal.PlayEffect( self.spawnArgs, "fx_muzzle", origin, dir.ToMat3( ), false, vec3_origin,
							  gameLocal.isMultiplayer );
	}
	return true;
}

// Use the actor hull for final clearance. AAS may use a larger bounding box.
bool jkx::SeekerPathToGoal( idAAS *aas, const idVec3 &origin, idVec3 &goal ) {
	if ( !aas || !aas->GetSettings( ) ) {
		return false;
	}
	const idVec3   size = aas->GetSettings( )->boundingBoxes[ 0 ][ 1 ];
	const idBounds search( -size, size );
	const int	   flags = AREA_REACHABLE_WALK | AREA_REACHABLE_FLY;
	const int	   from	 = aas->PointReachableAreaNum( origin, search, flags );
	const int	   to	 = aas->PointReachableAreaNum( goal, search, flags );
	if ( !from || !to || from == to ) {
		return false;
	}
	idVec3 start = origin;
	idVec3 end	 = goal;
	aas->PushPointIntoAreaNum( from, start );
	aas->PushPointIntoAreaNum( to, end );
	aasPath_t path;
	if ( !aas->FlyPathToGoal( path, from, start, to, end, TFL_FLY | TFL_AIR | TFL_WALK ) ) {
		return false;
	}
	goal = path.moveGoal;
	return true;
}

idVec3 jkx::SeekerOrbitVelocity( const idVec3 &direction, float phase ) {
	const float angle = MS2SEC( gameLocal.time ) + phase;
	return ( direction + idVec3( 56 * idMath::Cos( angle ), 56 * idMath::Sin( angle ), 40 ) ) * 0.8f;
}
