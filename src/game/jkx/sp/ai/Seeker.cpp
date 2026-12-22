// Both campaigns use g_cmds.cpp PickSeekerSpawnPoint and AI_Seeker.cpp.
#include "../../../Game_local.h"
#include "../../../Projectile.h"
#include "../../../ai/AI_Manager.h"
#include "../../../../aas/AASFile.h"
#include "Seeker.h"
#include "SeekerPolicy.h"
#include "../../ai/NPC.h"
#include "../../weapon/SaberBlade.h"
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
	phase = gameLocal.random.RandomFloat( ) * 6.3f;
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

bool jkxSeeker::Visible( idActor &actor ) const {
	// G_ClearLOS checks chest, then head, and allows three glass panes.
	const idVec3 spots[] = { jkx::OutcastActorOrigin( actor ), jk2::ActorHeadSpot( actor ) };
	for ( const idVec3 &spot : spots ) {
		idVec3			start  = GetPhysics( )->GetOrigin( );
		const idEntity *ignore = this;
		for ( int pane = 0; pane <= 3; ++pane ) {
			trace_t trace;
			gameLocal.TracePoint( this, trace, start, spot, MASK_OPAQUE, ignore );
			if ( trace.fraction == 1 || trace.c.entityNum == actor.entityNumber ) {
				return true;
			}
			ignore = gameLocal.GetTraceEntity( trace );
			if ( !ignore || !ignore->spawnArgs.GetBool( "breakable_glass" ) ) {
				break;
			}
			start = trace.endpos;
		}
	}
	return false;
}

idActor *jkxSeeker::FindEnemy( ) {
	float		 bestDistance = jkx::SEEKER_BEST_DISTANCE;
	idActor		*best		  = NULL;
	const idVec3 origin		  = GetPhysics( )->GetOrigin( );
	// Raven passes unshifted +/-1024 to EntitiesInBox. Preserve JKX's
	// drone-centered search on levels far from world zero.
	const idBounds box = idBounds( origin ).Expand( jkx::SEEKER_RADIUS );
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
		if ( !ent->IsType( jkxNPC::Type ) || ent->health <= 0 || ent->IsHidden( ) ||
			 ent->GetInstance( ) != GetInstance( ) || !box.IntersectsBounds( ent->GetPhysics( )->GetAbsBounds( ) ) ) {
			continue;
		}
		idActor	   *actor	 = static_cast<idActor *>( ent );
		const float distance = origin.Dist2XY( actor->GetPhysics( )->GetOrigin( ) );
		if ( jkx::SeekerCandidateSP( actor->team == AITEAM_MARINE, actor->team == AITEAM_NEUTRAL, distance,
									 bestDistance ) &&
			 Visible( *actor ) ) {
			best		 = actor;
			bestDistance = distance;
		}
	}
	if ( best ) {
		phase = gameLocal.random.RandomFloat( ) * 6.3f;
	}
	return best;
}

void jkxSeeker::Strafe( idVec3 &velocity ) {
	idActor		*target = enemy.GetEntity( );
	const bool	 local	= gameLocal.random.RandomFloat( ) > 0.7f || !target;
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	const float	 side	= gameLocal.random.RandomInt( 2 ) ? -1.0f : 1.0f;
	idMat3		 axis	= GetPhysics( )->GetAxis( );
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
	gameLocal.TracePoint( this, trace, origin, goal + lateral * 200, MASK_SOLID, this );
	if ( !jkx::SeekerStrafeSP( trace.fraction ) ) {
		return;
	}
	idVec3 impulse = local ? lateral * 100 : trace.endpos - origin;
	impulse.z	   = impulse.z * 0.25f + 32;
	velocity += impulse;
	StartSound( "snd_hiss", SND_CHANNEL_BODY, 0, false, NULL );
	spawnArgs.SetInt( "standTime", gameLocal.time + ( local ? 1000 : 2500 ) + gameLocal.random.RandomInt( 500 ) );
}

bool jkxSeeker::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	// Inventory seekers are always custom-gravity fliers. The falling
	// damage branch requires a prior loss of that state.
	idVec3 velocity = spawnArgs.GetVector( "seekerVelocity" );
	Strafe( velocity );
	spawnArgs.SetVector( "seekerVelocity", velocity );
	return idEntity::Pain( inflictor, attacker, damage, dir, location );
}

void jkxSeeker::MaintainHeight( idActor *target, idVec3 &velocity ) {
	if ( target && gameLocal.time >= spawnArgs.GetInt( "heightChange" ) ) {
		spawnArgs.SetInt( "heightChange", gameLocal.time + 1000 + jk2::RandomInteger( gameLocal.random, 2001 ) );
		const float z		= jkx::OutcastActorOrigin( *target ).z;
		const float height	= target->GetPhysics( )->GetAbsBounds( )[ 1 ].z - z;
		const float desired = z + jk2::RandomFloat( gameLocal.random, height * 0.5f, height + 8.0f );
		velocity.z			= jkx::SeekerHeightSP( velocity.z, desired - GetPhysics( )->GetOrigin( ).z );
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

void jkxSeeker::Fire( idActor &target ) {
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	idVec3		 dir	= jk2::ActorHeadSpot( target ) - origin;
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
	attackDelay = gameLocal.time + 250 + jk2::RandomInteger( gameLocal.random, 2251 );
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

void jkxSeeker::Navigate( idActor &target, idVec3 &velocity ) {
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	idVec3		 goal	= target.GetEyePosition( );
	trace_t		 ahead;
	gameLocal.TraceBounds( this, ahead, origin, goal, seekerBounds, MASK_PLAYERSOLID, this );
	if ( ahead.fraction < 1 && ahead.c.entityNum != target.entityNumber &&
		 SeekerPathToGoal( gameLocal.GetAAS( spawnArgs.GetString( "use_aas", "aas32" ) ), origin, goal ) &&
		 g_debugWeapon.GetBool( ) ) {
		gameLocal.Printf( "SEEKER_ROUTE from=%s goal=%s\n", origin.ToString( 1 ), goal.ToString( 1 ) );
	}
	idVec3		direction = goal - origin;
	const float distance  = direction.Normalize( );
	if ( distance > 0 ) {
		SetAxis( idAngles( 0, direction.ToYaw( ), 0 ).ToMat3( ) );
		velocity = direction * Min( distance * 10.0f, 500.0f );
	}
}

void jkxSeeker::Fly( idVec3 velocity ) {
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	const idVec3 step	= velocity * MS2SEC( gameLocal.msec );
	if ( step.LengthSqr( ) > 0 ) {
		trace_t trace;
		gameLocal.TraceBounds( this, trace, origin, origin + step, seekerBounds, MASK_PLAYERSOLID, this );
		if ( trace.fraction < 1 ) {
			velocity.ProjectOntoPlane( trace.c.normal );
			const idVec3 slide = velocity * ( MS2SEC( gameLocal.msec ) * ( 1 - trace.fraction ) );
			const idVec3 start = trace.endpos;
			gameLocal.TraceBounds( this, trace, start, start + slide, seekerBounds, MASK_PLAYERSOLID, this );
		}
		SetOrigin( trace.endpos );
		if ( trace.fraction < 1 ) {
			velocity.ProjectOntoPlane( trace.c.normal );
		}
	}
	spawnArgs.SetVector( "seekerVelocity", velocity );
	Present( );
}

void jkxSeeker::Think( ) {
	idPlayer *player = owner.GetEntity( );
	if ( !player || player->health <= 0 || health <= 0 || gameLocal.inCinematic || gameLocal.GetCamera( ) ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	// Keep flight continuous, but apply Raven's velocity increments and
	// damping only once per NPC behavior frame. Spawn args survive saves.
	idVec3 velocity = spawnArgs.GetVector( "seekerVelocity" );
	if ( gameLocal.time < spawnArgs.GetInt( "seekerThink" ) ) {
		Fly( velocity );
		return;
	}
	spawnArgs.SetInt( "seekerThink", gameLocal.time + 100 );
	idActor *target = enemy.GetEntity( );
	if ( target && ( target->health <= 0 || target->IsHidden( ) || target->GetInstance( ) != GetInstance( ) ||
					 target == player || !idStr::Icmp( target->spawnArgs.GetString( "npc_class" ), "seeker" ) ) ) {
		enemy  = NULL;
		target = NULL;
	}
	MaintainHeight( target, velocity );
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	if ( target ) {
		const bool visible = Visible( *target );
		const bool chase   = !spawnArgs.GetBool( "no_enemy_chase" );
		if ( visible || !chase ) {
			if ( count <= 0 ) {
				PostEventMS( &EV_Remove, 0 );
				return;
			}
			if ( gameLocal.time >= attackDelay ) {
				Fire( *target );
			}
		}
		const idVec3 goal	   = jkx::OutcastActorOrigin( *target );
		idVec3		 direction = goal - origin;
		SetAxis( idAngles( 0, direction.ToYaw( ), 0 ).ToMat3( ) );
		switch ( jkx::SeekerHuntSP( chase, visible, spawnArgs.GetInt( "standTime" ), gameLocal.time,
									origin.Dist2XY( goal ) ) ) {
			case jkx::seekerHunt_t::STRAFE:
				Strafe( velocity );
				break;
			case jkx::seekerHunt_t::ADVANCE:
				direction.Normalize( );
				velocity += direction * ( 10 + 2 * g_skill.GetInteger( ) );
				break;
			case jkx::seekerHunt_t::ROUTE:
				Navigate( *target, velocity );
				break;
			case jkx::seekerHunt_t::HOLD:
				break;
		}
	} else {
		idVec3 goal = jkx::OutcastActorOrigin( *player ) + idVec3( 0, 0, 40 );
		if ( g_debugWeapon.GetBool( ) ) {
			gameLocal.Printf( "SEEKER_FOLLOW distance=%.1f\n", ( goal - origin ).Length( ) );
		}
		if ( origin.Dist2XY( goal ) < Square( 80.0f ) ) {
			const float angle = MS2SEC( gameLocal.time ) + phase;
			goal += idVec3( 56 * idMath::Cos( angle ), 56 * idMath::Sin( angle ), 0 );
			velocity += ( goal - origin ) * 0.8f;
		} else {
			if ( gameLocal.time >= spawnArgs.GetInt( "seekerhiss" ) ) {
				StartSound( "snd_hiss", SND_CHANNEL_BODY, 0, false, NULL );
				spawnArgs.SetInt( "seekerhiss", gameLocal.time + 1000 + gameLocal.random.RandomInt( 1000 ) );
			}
			Navigate( *player, velocity );
		}
		// Loss of sight alone never restarts acquisition. Newly found
		// enemies enter Seeker_Attack on the next behavior tick.
		if ( enemyCheckDebounceTime < gameLocal.time ) {
			enemy				   = FindEnemy( );
			enemyCheckDebounceTime = gameLocal.time + 500;
		}
	}
	Fly( velocity );
}
