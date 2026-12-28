// Copyright (C) 2026 JKX
// Both campaigns use g_cmds.cpp PickSeekerSpawnPoint and AI_Seeker.cpp.
#include "../../../Game_local.h"
#include "../../../ai/AI_Manager.h"
#include "Seeker.h"
#include "../../ai/Seeker.h"
#include "../../OutcastRandom.h"
#include "../../gamesys/Timer.h"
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
		if ( jkx::LogEnabled( d_ai, 2 ) ) {
			gameLocal.Printf( "%s_SEEKER deploy=%d inventory=%d origin=%s\n",
							  title == jkx::GAME_JK3 ? "ACADEMY" : "OUTCAST", drone->entityNumber, inventory - 1,
							  trace.endpos.ToString( 1 ) );
		}
		return;
	}
}

void jkxSeeker::Spawn( ) {
	// The camera itself causes destruction, so Q4 must not pause this thinker.
	cinematic = true;
	phase = gameLocal.random.RandomFloat( ) * 6.3f;
	GetPhysics( )->SetContents( CONTENTS_BODY );
	fl.takedamage = true;
	BecomeActive( TH_THINK );
}

void jkxSeeker::Save( idSaveGame *savefile ) const {
	if ( jkx::LogEnabled( d_ai, 2 ) ) {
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
	if ( jkx::LogEnabled( d_ai, 2 ) ) {
		gameLocal.Printf( "SEEKER_RESTORE owner=%d enemy=%d ammo=%d next=%d scan=%d phase=%f\n", owner.GetSpawnId( ),
						  enemy.GetSpawnId( ), count, attackDelay, enemyCheckDebounceTime, phase );
	}
}

bool jkxSeeker::Visible( idActor &actor ) {
	return jkx::SeekerVisible( *this, actor );
}

idActor *jkxSeeker::FindEnemy( ) {
	idActor *best = jkx::AcquireSeekerEnemy( *this );
	if ( best ) {
		phase = gameLocal.random.RandomFloat( ) * 6.3f;
	}
	return best;
}

void jkxSeeker::Strafe( idVec3 &velocity ) {
	jkx::StrafeSeeker( *this, enemy.GetEntity( ), GetPhysics( )->GetAxis( ), velocity );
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
	jkx::MaintainSeekerHeight( *this, target, velocity );
}

void jkxSeeker::Fire( idActor &target ) {
	if ( !jkx::FireSeeker( *this, target, NULL ) ) {
		return;
	}
	attackDelay = gameLocal.time + 250 + jk2::RandomInteger( gameLocal.random, 2251 );
	--count;
	if ( jkx::LogEnabled( d_ai, 2 ) ) {
		gameLocal.Printf( "%s_SEEKER target=%d ammo=%d\n", GetGameTitle( ) == jkx::GAME_JK3 ? "ACADEMY" : "OUTCAST",
						  target.entityNumber, count );
	}
}

void jkxSeeker::Navigate( idActor &target, idVec3 &velocity, bool pursuit ) {
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	idVec3		 goal	= target.GetEyePosition( );
	trace_t		 ahead;
	gameLocal.TraceBounds( this, ahead, origin, goal, seekerBounds, MASK_PLAYERSOLID, this );
	if ( ahead.fraction < 1 && ahead.c.entityNum != target.entityNumber &&
		 jkx::SeekerPathToGoal( gameLocal.GetAAS( spawnArgs.GetString( "use_aas", "aas32" ) ), origin, goal ) &&
		 g_debugWeapon.GetBool( ) ) {
		gameLocal.Printf( "SEEKER_ROUTE from=%s goal=%s\n", origin.ToString( 1 ), goal.ToString( 1 ) );
	}
	idVec3		direction = goal - origin;
	const float distance  = direction.Normalize( );
	if ( distance > 0 ) {
		SetAxis( idAngles( 0, direction.ToYaw( ), 0 ).ToMat3( ) );
		if ( jkx::SeekerMoveToGoal( GetGameTitle( ) == jkx::GAME_JK3, pursuit ) ) {
			velocity = direction * Min( distance * 10.0f, 500.0f );
		} else {
			velocity += direction * jkx::SeekerThrust( g_skill.GetInteger( ) );
		}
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

void jkxSeeker::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( !fl.takedamage ) {
		return;
	}
	fl.takedamage = false;
	BecomeInactive( TH_THINK );
	GetPhysics( )->SetContents( 0 );
	jkx::SeekerDeath( spawnArgs, GetPhysics( )->GetOrigin( ) );
	PostEventMS( &EV_Remove, 0 );
}

void jkxSeeker::Think( ) {
	idPlayer *player = owner.GetEntity( );
	if ( !player || player->health <= 0 || health <= 0 ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	// NPC_BSSeeker_Default destroys a deployed drone on entering a camera,
	// through the same death path as expending its last round.
	if ( gameLocal.inCinematic || gameLocal.GetCamera( ) ) {
		Damage( this, this, vec3_origin, "damage_impact", 999, INVALID_JOINT );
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
		const bool				visible = Visible( *target );
		const bool				chase	= !spawnArgs.GetBool( "no_enemy_chase" );
		const jkx::seekerShot_t shot =
			jkx::SeekerRanged( chase, visible, count, !attackDelay || attackDelay < gameLocal.time );
		if ( shot == jkx::seekerShot_t::EXHAUSTED ) {
			Damage( this, this, vec3_origin, "damage_impact", 999, INVALID_JOINT );
			return;
		}
		if ( shot == jkx::seekerShot_t::FIRE ) {
			Fire( *target );
		}
		const idVec3 goal	   = jkx::OutcastActorOrigin( *target );
		idVec3		 direction = goal - origin;
		SetAxis( idAngles( 0, direction.ToYaw( ), 0 ).ToMat3( ) );
		switch ( jkx::SeekerHunt( chase, visible, spawnArgs.GetInt( "standTime" ), gameLocal.time,
								  origin.Dist2XY( goal ) ) ) {
			case jkx::seekerHunt_t::STRAFE:
				Strafe( velocity );
				break;
			case jkx::seekerHunt_t::ADVANCE:
				direction.Normalize( );
				velocity += direction * jkx::SeekerThrust( g_skill.GetInteger( ) );
				break;
			case jkx::seekerHunt_t::ROUTE:
				Navigate( *target, velocity, true );
				break;
			case jkx::seekerHunt_t::HOLD:
				break;
		}
	} else {
		idVec3 goal = jkx::OutcastActorOrigin( *player ) + idVec3( 0, 0, 40 );
		if ( g_debugWeapon.GetBool( ) ) {
			gameLocal.Printf( "SEEKER_FOLLOW distance=%.1f\n", ( goal - origin ).Length( ) );
		}
		if ( jkx::SeekerOrbit( origin.Dist2XY( goal ) ) ) {
			velocity += jkx::SeekerOrbitVelocity( jkx::OutcastActorOrigin( *player ) - origin, phase );
		} else {
			if ( jkx::TimerDone( spawnArgs, "seekerhiss", gameLocal.time ) ) {
				StartSound( "snd_hiss", SND_CHANNEL_BODY, 0, false, NULL );
				spawnArgs.SetInt( "seekerhiss", gameLocal.time + 1000 + gameLocal.random.RandomInt( 1000 ) );
			}
			Navigate( *player, velocity, false );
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
