// Raven JK2MP and JK3MP, g_items.c ItemUse_Seeker and w_force.c SeekerDroneUpdate.
#include "../../Game_local.h"
#include "../../Projectile.h"
#include "SeekerDrone.h"
#include "../mp/Holdable.h"

CLASS_DECLARATION( idEntity, jkxSeekerDrone )
END_CLASS

void jkxSeekerDrone::Spawn( ) {
	GetPhysics( )->SetContents( 0 );
	BecomeActive( TH_THINK );
}

bool jkxSeekerDrone::Deploy( idPlayer &player ) {
	idDict args;
	args.SetVector( "origin", player.GetEyePosition( ) );
	idEntity *body = gameLocal.SpawnEntityDef( "seeker_mp", &args );
	if ( !body || !body->IsType( Type ) ) {
		return false;
	}
	jkxSeekerDrone *drone = static_cast<jkxSeekerDrone *>( body );
	drone->SetInstance( player.GetInstance( ) );
	drone->owner		  = &player;
	drone->droneExistTime = gameLocal.time + jkx::seekerLifetimeMP;
	drone->droneFireTime  = gameLocal.time + 1500;
	return true;
}

void jkxSeekerDrone::WriteToSnapshot( idBitMsgDelta &msg ) const {
	msg.WriteLong( owner.GetSpawnId( ) );
	msg.WriteLong( droneExistTime );
}

void jkxSeekerDrone::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	owner.SetSpawnId( msg.ReadLong( ) );
	droneExistTime = msg.ReadLong( );
	UpdateOrbit( );
}

void jkxSeekerDrone::ClientPredictionThink( ) {
	UpdateOrbit( );
	Present( );
}

void jkxSeekerDrone::UpdateOrbit( ) {
	idPlayer *player = owner.GetEntity( );
	if ( !player || player->health <= 0 || player->spectating ||
		 !jkx::SeekerActiveMP( gameLocal.time, droneExistTime ) ) {
		Hide( );
		return;
	}
	if ( IsHidden( ) ) {
		Show( );
	}
	const float	 angle = ( ( gameLocal.time / 12 ) & 255 ) * idMath::TWO_PI / 255;
	const float	 x	   = idMath::Cos( angle );
	const idVec3 offset( 20 * x, 20 * idMath::Sin( angle ), 64 + 5 * x );
	SetOrigin( player->GetPhysics( )->GetOrigin( ) + offset );
	SetAxis( idAngles( 0, player->viewAngles.yaw, 0 ).ToMat3( ) );
	UpdateVisuals( );
}

idPlayer *jkxSeekerDrone::FindGenericEnemyIndex( idPlayer &player ) {
	const idVec3 start	 = player.GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 );
	const idVec3 forward = player.viewAngles.ToForward( );
	float		 nearest = idMath::INFINITY;
	idPlayer	*best	 = NULL;
	for ( int i = 0; i < gameLocal.numClients; i++ ) {
		idPlayer *other = gameLocal.GetClientByNum( i );
		if ( !other || other == &player || other->health <= 0 || other->spectating || other->fl.notarget ||
			 other->GetInstance( ) != GetInstance( ) || !gameLocal.mpGame.CanPlay( other ) ||
			 ( gameLocal.PlayersShareSide( ) && other->team == player.team ) ) {
			continue;
		}
		const idVec3 end	  = other->GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 );
		idVec3		 dir	  = end - start;
		const float	 distance = dir.Normalize( );
		if ( dir * forward <= 0.8f || ( distance >= nearest && other != enemy.GetEntity( ) ) ) {
			continue;
		}
		trace_t tr;
		gameLocal.TracePoint( &player, tr, start, end, MASK_SOLID, &player );
		if ( tr.fraction < 1 ) {
			continue;
		}
		if ( other == enemy.GetEntity( ) ) {
			return other;
		}
		nearest = distance;
		best	= other;
	}
	return best;
}

void jkxSeekerDrone::Think( ) {
	UpdateOrbit( );
	if ( gameLocal.isClient ) {
		Present( );
		return;
	}
	if ( IsHidden( ) ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	Present( );
	idPlayer *player = owner.GetEntity( );
	if ( !player || !jkx::SeekerFireReadyMP( gameLocal.time, droneExistTime, droneFireTime ) ) {
		return;
	}
	enemy			 = FindGenericEnemyIndex( *player );
	idPlayer *target = enemy.GetEntity( );
	if ( !target ) {
		return;
	}
	const idVec3 org = GetPhysics( )->GetOrigin( );
	const idVec3 end = target->GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 );
	trace_t		 tr;
	gameLocal.TracePoint( this, tr, org, end, MASK_SOLID, this );
	if ( tr.fraction < 1 ) {
		return;
	}
	idVec3 dir = end - org;
	dir.Normalize( );
	idEntity *entity = gameLocal.SpawnEntityDef( "seeker_projectile_mp", NULL );
	if ( entity && entity->IsType( idProjectile::Type ) ) {
		idProjectile *shot = static_cast<idProjectile *>( entity );
		shot->SetInstance( GetInstance( ) );
		shot->Create( player, org, dir );
		shot->Launch( org, dir, vec3_origin );
		StartSound( "snd_fire", SND_CHANNEL_WEAPON, 0, true, NULL );
		droneFireTime = gameLocal.time + 400 + gameLocal.random.RandomInt( 301 );
		if ( bot_debug.GetInteger( ) ) {
			gameLocal.Printf( "JKX_SEEKER_FIRE slot=%d target=%d time=%d\n", player->entityNumber, target->entityNumber,
							  gameLocal.time );
		}
	}
}
