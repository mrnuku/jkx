// Copyright (C) 2026 JKX
// Raven JK2MP and JK3MP, g_items.c ItemUse_Seeker and w_force.c SeekerDroneUpdate.
#include "../../Game_local.h"
#include "../../Projectile.h"
#include "SeekerDrone.h"
#include "../common/gamesys/WorldSound.h"
#include "../mp/Holdable.h"
#include "../jk3mp/Siege.h"
#include "../mp/Deployable.h"

CLASS_DECLARATION( idEntity, jkxSeekerDrone )
END_CLASS

void jkxSeekerDrone::Spawn( ) {
	GetPhysics( )->SetContents( 0 );
	BecomeActive( TH_THINK );
}

static idCVar d_siegeSeekerNPC( "d_siegeSeekerNPC", "0", CVAR_GAME | CVAR_BOOL | CVAR_CHEAT,
								"Deploy an NPC instead of the orbiting Seeker in Siege" );

static void SpawnSeekerJK3MP( idPlayer &player ) {
	// NPC_SpawnType projects along the full view vector, then probes down.
	// Its final +24 cancels the converter's translation to native NPC feet.
	const idVec3 start = player.GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 );
	trace_t		 ahead;
	gameLocal.TracePoint( &player, ahead, start, start + 64.0f * player.viewAngles.ToForward( ), MASK_SOLID, &player );
	trace_t floor;
	gameLocal.TracePoint( &player, floor, ahead.endpos, ahead.endpos - idVec3( 0, 0, 24 ), MASK_SOLID, &player );

	idDict args;
	args.SetVector( "origin", floor.endpos );
	args.SetFloat( "angle", player.viewAngles.yaw );
	args.SetAngles( "npc_spawn_angles", idAngles( 0, player.viewAngles.yaw, 0 ) );
	args.SetInt( "instance", player.GetInstance( ) );
	args.SetInt( "seekerOwnerId", gameLocal.GetSpawnId( &player ) );
	args.Set( "npc_team", jkx::SeekerSideJK3MP( player.team == TEAM_STROGG, player.team == TEAM_MARINE ) );
	idEntity *npc = gameLocal.SpawnEntityDef( "jk3_arena_npc_remote", &args );
	if ( npc && npc->GetPhysics( )->GetClipModel( ) ) {
		npc->GetPhysics( )->GetClipModel( )->SetOwner( &player );
	}
}

bool jkxSeekerDrone::Deploy( idPlayer &player, int &until ) {
	const int deadline = jkx::SeekerDeadlineMP( gameLocal.time, jkx::SiegeJK3MP( ), d_siegeSeekerNPC.GetBool( ) );
	if ( !deadline ) {
		SpawnSeekerJK3MP( player );
		until = 0;
		return true;
	}
	idDict args;
	args.SetVector( "origin", player.GetEyePosition( ) );
	idEntity *body = gameLocal.SpawnEntityDef( "seeker_mp", &args );
	if ( !body || !body->IsType( Type ) ) {
		return false;
	}
	jkxSeekerDrone *drone = static_cast<jkxSeekerDrone *>( body );
	drone->SetInstance( player.GetInstance( ) );
	drone->owner		  = &player;
	drone->droneExistTime = deadline;
	until				  = deadline;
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

void jkxSeekerDrone::FireSound( const idVec3 &origin ) const {
	// Outcast ignores the caller's channel for EV_GENERAL_SOUND. Academy carries it.
	const s_channelType channel = gameLocal.gameTitle == jkx::GAME_JK3 ? SND_CHANNEL_WEAPON : SND_CHANNEL_VOICE;
	jkx::SoundAtSpot( origin, declManager->FindSound( spawnArgs.GetString( "snd_fire" ), false ), channel );
}

bool jkxSeekerDrone::ClientReceiveEvent( int event, int time, const idBitMsg &msg ) {
	if ( event != EVENT_DRONE_FIRE ) {
		return idEntity::ClientReceiveEvent( event, time, msg );
	}
	if ( msg.GetRemainingReadBits( ) == 96 ) {
		idVec3 origin;
		for ( int i = 0; i < 3; ++i ) {
			origin[ i ] = msg.ReadFloat( );
		}
		FireSound( origin );
	}
	return true;
}

void jkxSeekerDrone::ClientPredictionThink( ) {
	UpdateOrbit( );
	Present( );
}

void jkxSeekerDrone::UpdateOrbit( ) {
	idPlayer *player = owner.GetEntity( );
	if ( !player || player->GetInstance( ) != GetInstance( ) || player->spectating ) {
		Hide( );
		return;
	}
	const int	 remaining = droneExistTime - gameLocal.time;
	const bool	 expired   = player->health <= 0 || !jkx::SeekerActiveMP( gameLocal.time, droneExistTime );
	const float	 angle	   = ( ( gameLocal.time / 12 ) & 255 ) * idMath::TWO_PI / 255;
	const float	 x		   = idMath::Cos( angle );
	const float	 y		   = idMath::Sin( angle );
	const int	 drop	   = expired ? ( player->health <= 0 ? 0 : 54 ) : jkx::SeekerDropMP( remaining );
	const idVec3 org	   = player->GetPhysics( )->GetOrigin( ) + idVec3( 20 * x, 20 * y, 64 + 5 * x - drop );
	if ( expired ) {
		if ( !gameLocal.isClient ) {
			const char *effect = GetGameTitle( ) == jkx::GAME_JK3 ? "fx_expire_academy" : "fx_expire_outcast";
			gameLocal.PlayEffect( spawnArgs, effect, org, idVec3( 0, 0, 1 ).ToMat3( ), false, vec3_origin, true );
		}
		Hide( );
		return;
	}
	if ( IsHidden( ) ) {
		Show( );
	}
	SetOrigin( org );
	// Target retention runs every update, including the initial fire delay.
	// Remote clients only reconstruct the visual aim from visible players.
	if ( remaining >= 5000 ) {
		enemy = FindGenericEnemyIndex( *player );
	} else {
		enemy = NULL;
	}
	idPlayer *target = enemy.GetEntity( );
	if ( target ) {
		const idVec3 aim = target->GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 ) - org;
		SetAxis( aim.ToAngles( ).ToMat3( ) );
	} else {
		SetAxis( idAngles( y * 30, RAD2DEG( angle ) + 90, 0 ).ToMat3( ) );
	}
	UpdateVisuals( );
}

idPlayer *jkxSeekerDrone::FindGenericEnemyIndex( idPlayer &player ) {
	const idVec3 start	 = player.GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 );
	const idVec3 forward = player.viewAngles.ToForward( );
	float		 nearest = idMath::INFINITY;
	idPlayer	*best	 = NULL;
	for ( int i = 0; i < gameLocal.numClients; i++ ) {
		idPlayer *other = gameLocal.GetClientByNum( i );
		if ( !other || other == &player || other->health <= 0 || other->spectating ||
			 other->GetInstance( ) != GetInstance( ) ||
			 ( gameLocal.isClient ? other->IsHidden( ) : !gameLocal.mpGame.CanPlay( other ) ) ||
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
	if ( player && gameLocal.time > droneExistTime - 5000 && droneFireTime < gameLocal.time ) {
		player->StartSoundShader( declManager->FindSound( spawnArgs.GetString( "snd_warning" ), false ),
								  SND_CHANNEL_BODY, 0, true, NULL );
		droneFireTime = gameLocal.time + 100;
	}
	if ( !player || !jkx::SeekerFireReadyMP( gameLocal.time, droneExistTime, droneFireTime ) ) {
		return;
	}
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
	idEntity *entity = gameLocal.SpawnEntityDef( spawnArgs.GetString( "def_projectile" ), NULL );
	if ( entity && entity->IsType( idProjectile::Type ) ) {
		idProjectile *shot = static_cast<idProjectile *>( entity );
		shot->SetInstance( GetInstance( ) );
		shot->Create( player, org, dir );
		shot->Launch( org, dir, vec3_origin );
		// Replicate the launch point, not the drone's later orbit position.
		byte	 buffer[ 12 ];
		idBitMsg msg;
		msg.Init( buffer, sizeof( buffer ) );
		msg.BeginWriting( );
		for ( int i = 0; i < 3; ++i ) {
			msg.WriteFloat( org[ i ] );
		}
		ServerSendInstanceEvent( EVENT_DRONE_FIRE, &msg, false, -1 );
		const idPlayer *listener = gameLocal.GetLocalPlayer( );
		if ( listener && listener->GetInstance( ) == GetInstance( ) ) {
			FireSound( org );
		}
		droneFireTime = gameLocal.time + 400 + gameLocal.random.RandomInt( 301 );
		if ( bot_debug.GetInteger( ) ) {
			gameLocal.Printf( "JKX_SEEKER_FIRE slot=%d target=%d time=%d\n", player->entityNumber, target->entityNumber,
							  gameLocal.time );
		}
	}
}
