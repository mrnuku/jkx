// Copyright (C) 2026 JKX
// Raven AI_Seeker.cpp and NPC_AI_Seeker.c, with OpenJK fixes.
// The arena's optional spawned NPC shares this behavior with campaign
// Seekers. The player-state holdable and Boba Fett have separate owners.
#include "Seeker.h"

void jkxNPC::SeekerPain( ) {
	if ( !spawnArgs.GetBool( "custom_gravity" ) && !spawnArgs.GetBool( "seekerFalling" ) ) {
		// Taking damage after losing flight is normally fatal. Do not recurse
		// into a second fall through the regular pain callback if protected.
		spawnArgs.SetBool( "seekerFalling", true );
		Damage( gameLocal.world, gameLocal.world, vec3_origin, "damage_fall", 999, INVALID_JOINT );
		spawnArgs.Delete( "seekerFalling" );
		if ( health <= 0 ) {
			return;
		}
	}
	idEntity *target   = GetEnemy( );
	idVec3	  velocity = physicsObj.GetLinearVelocity( );
	jkx::StrafeSeeker( *this, target && target->IsType( idActor::Type ) ? static_cast<idActor *>( target ) : NULL,
					   viewAxis, velocity );
	physicsObj.SetLinearVelocity( velocity );
}

void jkxNPC::SeekerThink( ) {
	const int  now	 = gameLocal.time;
	const bool arena = gameLocal.isMultiplayer;
	if ( gameLocal.isClient || health <= 0 || IsHidden( ) || ( arena && GetGameTitle( ) != jkx::GAME_JK3 ) ) {
		return;
	}
	if ( !arena ) {
		if ( gameLocal.inCinematic || gameLocal.GetCamera( ) ) {
			Damage( this, this, vec3_origin, "damage_impact", 999, INVALID_JOINT );
			return;
		}
		// Campaign ThinkNPC is called each physics frame. Arena dispatch
		// already observes the server's behavior cadence.
		if ( now < spawnArgs.GetInt( "seekerThink" ) ) {
			return;
		}
		spawnArgs.SetInt( "seekerThink", now + 100 );
	}

	const int			  ownerId = arena ? spawnArgs.GetInt( "seekerOwnerId" ) : 0;
	idEntityPtr<idEntity> deployedBy;
	idEntity			 *leaderEntity = arena ? gameLocal.GetClientByNum( 0 ) : gameLocal.GetLocalPlayer( );
	if ( ownerId ) {
		// The MP port checked client zero even with another owner. A
		// disconnected owner must not transfer its drone to a reused slot.
		leaderEntity = deployedBy.SetSpawnId( ownerId ) ? deployedBy.GetEntity( ) : NULL;
		if ( !leaderEntity || !leaderEntity->IsType( idPlayer::Type ) || leaderEntity->health <= 0 ||
			 leaderEntity->GetInstance( ) != GetInstance( ) || static_cast<idPlayer *>( leaderEntity )->spectating ) {
			Damage( gameLocal.world, gameLocal.world, vec3_origin, "damage_telefrag", 1, INVALID_JOINT );
			return;
		}
	}

	float phase = spawnArgs.GetFloat( "seekerPhase" );
	if ( phase == 0 ) {
		phase = gameLocal.random.RandomFloat( ) * 6.3f;
		spawnArgs.SetFloat( "seekerPhase", phase );
	}
	idEntity *current = GetEnemy( );
	if ( current &&
		 ( !current->IsType( idActor::Type ) || current->IsHidden( ) || current->GetInstance( ) != GetInstance( ) ||
		   !jkx::SeekerRetains( current->health > 0, current->entityNumber,
								!idStr::Icmp( current->spawnArgs.GetString( "npc_class" ), "seeker" ) ) ) ) {
		ClearEnemy( );
		current = NULL;
	}
	idActor		*target	  = static_cast<idActor *>( current );
	const idVec3 origin	  = jkx::OutcastActorOrigin( *this );
	idVec3		 velocity = physicsObj.GetLinearVelocity( );
	jkx::MaintainSeekerHeight( *this, target, velocity );
	idActor *goal	 = target;
	bool	 route	 = false;
	bool	 advance = false;
	if ( target ) {
		const bool visible = jkx::SeekerVisible( *this, *target );
		const bool chase   = arena ? spawnArgs.GetBool( "chaseEnemies", "1" ) : !spawnArgs.GetBool( "no_enemy_chase" );
		const int  rounds  = spawnArgs.GetInt( "count" );
		const jkx::seekerShot_t action =
			jkx::SeekerRanged( chase, visible, rounds, jkx::TimerDone( spawnArgs, "attackDelay", now ) );
		if ( action == jkx::seekerShot_t::EXHAUSTED ) {
			Damage( this, this, vec3_origin, "damage_impact", 999, INVALID_JOINT );
			return;
		}
		if ( action == jkx::seekerShot_t::FIRE ) {
			spawnArgs.SetInt( "attackDelay", now + 250 + jk2::RandomInteger( gameLocal.random, 2251 ) );
			if ( jkx::FireSeeker( *this, *target, ownerId ? leaderEntity : NULL ) ) {
				spawnArgs.SetInt( "count", rounds - 1 );
			}
		}
		const idVec3 spot = jkx::OutcastActorOrigin( *target );
		if ( chase ) {
			TurnToward( spot );
		}
		switch ( jkx::SeekerHunt( chase, visible, spawnArgs.GetInt( "standTime" ), now, origin.Dist2XY( spot ) ) ) {
			case jkx::seekerHunt_t::STRAFE:
				jkx::StrafeSeeker( *this, target, viewAxis, velocity );
				break;
			case jkx::seekerHunt_t::ADVANCE:
				advance = true;
				break;
			case jkx::seekerHunt_t::ROUTE:
				route = true;
				break;
			case jkx::seekerHunt_t::HOLD:
				break;
		}
	} else if ( leaderEntity && leaderEntity != this && leaderEntity->IsType( idActor::Type ) &&
				leaderEntity->GetInstance( ) == GetInstance( ) ) {
		goal			  = static_cast<idActor *>( leaderEntity );
		const idVec3 spot = jkx::OutcastActorOrigin( *goal );
		if ( jkx::SeekerOrbit( origin.Dist2XY( spot ) ) ) {
			velocity += jkx::SeekerOrbitVelocity( spot - origin, phase );
		} else {
			if ( jkx::TimerDone( spawnArgs, "seekerhiss", now ) ) {
				StartSound( "snd_hiss", SND_CHANNEL_BODY, 0, arena, NULL );
				spawnArgs.SetInt( "seekerhiss", now + 1000 + gameLocal.random.RandomInt( 1000 ) );
			}
			route = true;
		}
		if ( spawnArgs.GetInt( "enemyCheckDebounceTime" ) < now ) {
			if ( idActor *found = jkx::AcquireSeekerEnemy( *this ) ) {
				if ( SetEnemy( found ) ) {
					spawnArgs.SetFloat( "seekerPhase", gameLocal.random.RandomFloat( ) * 6.3f );
				}
			}
			spawnArgs.SetInt( "enemyCheckDebounceTime", now + 500 );
		}
	}
	if ( route || advance ) {
		idVec3 next	 = jkx::OutcastActorOrigin( *goal );
		bool   valid = true;
		if ( route ) {
			if ( arena && target ) {
				// Seeker_Hunt asks for a direction. Seeker_FollowPlayer
				// below uses the ordinary NPC_MoveToGoal path instead.
				idVec3 direction;
				valid = FlightRouteJK3MP( *target, direction );
				if ( valid ) {
					next = origin + direction;
				}
			} else if ( arena ) {
				const idVec3 dest = move.moveDest;
				move.moveDest	  = goal->GetPhysics( )->GetOrigin( );
				valid			  = MoveDirectionJK3MP( move.moveDest, goal, next );
				move.moveDest	  = dest;
			} else {
				jkx::SeekerPathToGoal( aas, origin, next );
			}
		}
		if ( valid ) {
			idVec3		direction = next - origin;
			const float distance  = direction.Normalize( );
			if ( advance || !jkx::SeekerMoveToGoal( !arena && GetGameTitle( ) == jkx::GAME_JK3, target != NULL ) ) {
				velocity += direction * jkx::SeekerThrust( arena ? g_npcspskill.GetInteger( ) : g_skill.GetInteger( ) );
			} else {
				TurnToward( next );
				velocity = direction * Min( distance * 10.0f, 500.0f );
			}
		}
	}
	physicsObj.SetLinearVelocity( velocity );
}
