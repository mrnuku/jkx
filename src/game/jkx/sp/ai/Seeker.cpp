// Both campaigns use g_cmds.cpp PickSeekerSpawnPoint and AI_Seeker.cpp.
#include "../../../Game_local.h"
#include "../../../Projectile.h"
#include "../../../ai/AI_Manager.h"
#include "../../../../aas/AASFile.h"
#include "Seeker.h"
#include "../Inventory.h"

CLASS_DECLARATION( idEntity, jkxSeeker )
END_CLASS

static const idBounds seekerBounds( idVec3( -8, -8, -24 ), idVec3( 8, 8, 8 ) );

void jkxSeeker::Use( idPlayer &player ) {
	const int			   inventory = player.spawnArgs.GetInt( "seeker_count" );
	const jkx::gameTitle_t title	 = jkx::CampaignTitle( player.GetGameTitle( ), gameLocal.isMultiplayer );
	if ( title == jkx::TITLE_UNSET || player.health <= 0 || gameLocal.inCinematic || gameLocal.GetCamera( ) ||
		 player.GetPrivateCameraView( ) ||
		 !jkx::SeekerReadySP( inventory, gameLocal.time, player.spawnArgs.GetInt( "seeker_until" ) ) ) {
		return;
	}
	const idMat3 axis = player.viewAngles.ToMat3( );
	const idVec3 start =
		player.GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, player.GetPhysics( )->GetBounds( )[ 0 ].z + 24 );
	idVec3 forward		   = axis[ 0 ];
	forward.z			   = 0.3f;
	const idVec3 offsets[] = { forward * 48 + axis[ 1 ] * 8, -axis[ 1 ] * 48, axis[ 1 ] * 48, -axis[ 0 ] * 48 };
	for ( const idVec3 &offset : offsets ) {
		trace_t trace;
		gameLocal.TraceBounds( &player, trace, start, start + offset, seekerBounds, MASK_PLAYERSOLID, &player );
		if ( trace.fraction < 1 ) {
			continue;
		}
		idDict args;
		args.SetVector( "origin", trace.endpos );
		args.Set( "title", jkx::GameTitleName( player.GetGameTitle( ) ) );
		args.SetFloat( "angle", player.viewAngles.yaw );
		idEntity *entity =
			gameLocal.SpawnEntityDef( title == jkx::GAME_JK3 ? "academy_seeker" : "outcast_seeker", &args );
		if ( !entity || !entity->IsType( Type ) ) {
			return;
		}
		jkxSeeker *drone = static_cast<jkxSeeker *>( entity );
		drone->owner	 = &player;
		drone->SetInstance( player.GetInstance( ) );
		drone->StartSound( "snd_hiss", SND_CHANNEL_BODY, 0, false, NULL );
		// Raven's Cmd_UseSeeker_f spends the item and starts the one-second
		// lockout only after finding room for the drone.
		player.spawnArgs.SetInt( "seeker_count", inventory - 1 );
		player.spawnArgs.SetInt( "seeker_until", gameLocal.time + 1000 );
		if ( developer.GetBool( ) ) {
			gameLocal.Printf( "%s_SEEKER deploy=%d inventory=%d origin=%s\n",
							  title == jkx::GAME_JK3 ? "ACADEMY" : "OUTCAST", drone->entityNumber, inventory - 1,
							  trace.endpos.ToString( 1 ) );
		}
		return;
	}
}

void jkxSeeker::Spawn( ) {
	phase = gameLocal.random.RandomFloat( ) * idMath::TWO_PI;
	GetPhysics( )->SetContents( CONTENTS_BODY );
	fl.takedamage = true;
	BecomeActive( TH_THINK );
}

void jkxSeeker::Save( idSaveGame *savefile ) const {
	if ( developer.GetBool( ) ) {
		gameLocal.Printf( "SEEKER_SAVE owner=%d enemy=%d ammo=%d next=%d scan=%d phase=%f\n", owner.GetSpawnId( ),
						  enemy.GetSpawnId( ), count, attackDelay, enemyCheckDebounceTime, phase );
	}
	owner.Save( savefile );
	enemy.Save( savefile );
	savefile->WriteInt( attackDelay );
	savefile->WriteInt( enemyCheckDebounceTime );
	savefile->WriteInt( count );
	savefile->WriteFloat( phase );
}

void jkxSeeker::Restore( idRestoreGame *savefile ) {
	owner.Restore( savefile );
	enemy.Restore( savefile );
	savefile->ReadInt( attackDelay );
	savefile->ReadInt( enemyCheckDebounceTime );
	savefile->ReadInt( count );
	savefile->ReadFloat( phase );
	if ( developer.GetBool( ) ) {
		gameLocal.Printf( "SEEKER_RESTORE owner=%d enemy=%d ammo=%d next=%d scan=%d phase=%f\n", owner.GetSpawnId( ),
						  enemy.GetSpawnId( ), count, attackDelay, enemyCheckDebounceTime, phase );
	}
}

bool jkxSeeker::Visible( const idActor &actor ) const {
	if ( actor.health <= 0 || actor.fl.notarget || !actor.fl.takedamage || actor.IsHidden( ) ||
		 actor.team != AITEAM_STROGG || actor.GetInstance( ) != GetInstance( ) ) {
		return false;
	}
	trace_t trace;
	gameLocal.TracePoint( this, trace, GetPhysics( )->GetOrigin( ), actor.GetEyePosition( ), MASK_SHOT_BOUNDINGBOX,
						  this );
	return trace.fraction == 1 || trace.c.entityNum == actor.entityNumber;
}

idActor *jkxSeeker::FindEnemy( ) {
	float	 bestDistance = Square( 1024.0f );
	idActor *best		  = NULL;
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
		if ( !ent->IsType( idActor::Type ) ) {
			continue;
		}
		idActor	   *actor	 = static_cast<idActor *>( ent );
		const float distance = ( actor->GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetOrigin( ) ).LengthSqr( );
		if ( distance < bestDistance && Visible( *actor ) ) {
			best		 = actor;
			bestDistance = distance;
		}
	}
	return best;
}

void jkxSeeker::Fire( const idActor &target ) {
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	idVec3		 dir	= target.GetEyePosition( ) - origin;
	dir.Normalize( );
	const idVec3 muzzle = origin + dir * 15;
	idEntity	*entity = gameLocal.SpawnEntityDef( "academy_seeker_projectile", NULL );
	if ( !entity || !entity->IsType( idProjectile::Type ) ) {
		return;
	}
	idProjectile *shot = static_cast<idProjectile *>( entity );
	shot->SetInstance( GetInstance( ) );
	shot->Create( this, muzzle, dir );
	shot->Launch( muzzle, dir, vec3_origin );
	attackDelay = gameLocal.time + 250 + gameLocal.random.RandomInt( 2251 );
	--count;
	if ( developer.GetBool( ) ) {
		gameLocal.Printf( "%s_SEEKER target=%d ammo=%d\n", GetGameTitle( ) == jkx::GAME_JK3 ? "ACADEMY" : "OUTCAST",
						  target.entityNumber, count );
	}
}

// Use the actor hull for final clearance. AAS may use a larger bounding box.
static bool SeekerPathToGoal( idAAS *aas, const idVec3 &origin, idVec3 &goal ) {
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

void jkxSeeker::Think( ) {
	idPlayer *player = owner.GetEntity( );
	if ( !player || player->health <= 0 || health <= 0 || count <= 0 ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	idActor *target = enemy.GetEntity( );
	if ( target && !Visible( *target ) ) {
		target = NULL;
		enemy  = NULL;
	}
	if ( !target && gameLocal.time >= enemyCheckDebounceTime ) {
		enemyCheckDebounceTime = gameLocal.time + 500;
		target				   = FindEnemy( );
		enemy				   = target;
	}
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	idVec3		 goal;
	if ( target ) {
		goal = target->GetEyePosition( );
		if ( gameLocal.time >= attackDelay ) {
			Fire( *target );
		}
	} else {
		goal = player->GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 64 );
		if ( g_debugWeapon.GetBool( ) && gameLocal.time / 500 != ( gameLocal.time - gameLocal.msec ) / 500 ) {
			gameLocal.Printf( "SEEKER_FOLLOW distance=%.1f\n", ( goal - origin ).Length( ) );
		}
		if ( origin.Dist2XY( goal ) < Square( 80.0f ) ) {
			const float angle = MS2SEC( gameLocal.time ) + phase;
			goal += idVec3( 56 * idMath::Cos( angle ), 56 * idMath::Sin( angle ), 0 );
		} else {
			goal.z = player->GetEyePosition( ).z;
		}
	}
	const idVec3 pursuit = goal - origin;
	const bool	 advance = !target || pursuit.LengthSqr( ) > Square( 80.0f );
	if ( advance ) {
		trace_t ahead;
		gameLocal.TraceBounds( this, ahead, origin, goal, seekerBounds, MASK_PLAYERSOLID, this );
		if ( ahead.fraction < 1 && ahead.c.entityNum != ( target ? target->entityNumber : player->entityNumber ) ) {
			if ( SeekerPathToGoal( gameLocal.GetAAS( spawnArgs.GetString( "use_aas", "aas32" ) ), origin, goal ) ) {
				if ( g_debugWeapon.GetBool( ) ) {
					gameLocal.Printf( "SEEKER_ROUTE from=%s goal=%s\n", origin.ToString( 1 ), goal.ToString( 1 ) );
				}
			}
		}
	}
	idVec3		direction = goal - origin;
	const float distance  = direction.Normalize( );
	if ( distance > 0 ) {
		SetAxis( idAngles( 0, direction.ToYaw( ), 0 ).ToMat3( ) );
		if ( advance ) {
			const float step = Min( distance, MS2SEC( gameLocal.msec ) * 500.0f );
			trace_t		trace;
			gameLocal.TraceBounds( this, trace, origin, origin + direction * step, seekerBounds, MASK_PLAYERSOLID,
								   this );
			if ( trace.fraction < 1 ) {
				idVec3 slide = direction * ( step * ( 1 - trace.fraction ) );
				slide.ProjectOntoPlane( trace.c.normal );
				const idVec3 start = trace.endpos;
				gameLocal.TraceBounds( this, trace, start, start + slide, seekerBounds, MASK_PLAYERSOLID, this );
			}
			SetOrigin( trace.endpos );
		}
	}
	Present( );
}
