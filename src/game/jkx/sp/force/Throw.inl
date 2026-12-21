#include "../../force/Door.h"

static bool ForceThrowable( idPlayer &player, idEntity *entity, bool pull, int rank ) {
	return entity != NULL &&
		   ( entity->IsType( idMoveable::Type ) || entity->IsType( jkxJedi::Type ) ||
			 ( entity->IsType( jkxStormtrooper::Type ) &&
			   static_cast<const jkxStormtrooper *>( entity )->ForceThrowReceiver( ) ) ||
			 ( pull && entity->IsType( jkxNPC::Type ) &&
			   jkxNPC::CanPullWeapon( player, *static_cast<jkxNPC *>( entity ), rank ) ) ||
			 IsLooseForceTarget( *entity ) ) &&
		   !entity->IsHidden( ) && entity->GetBindMaster( ) == NULL && !entity->spawnArgs.GetBool( "force_immune" );
}

static bool ApplyForceThrow( idPlayer *player, idEntity *entity, bool pull, int powerLevel ) {
	if ( IsLooseForceTarget( *entity ) ) {
		return ThrowLooseTarget( *player, *entity, pull, powerLevel );
	}
	if ( entity->IsType( jkxStormtrooper::Type ) && static_cast<jkxStormtrooper *>( entity )->ForceThrowReceiver( ) ) {
		static_cast<jkxStormtrooper *>( entity )->ReceiveForceThrow( *player, pull, powerLevel );
		return true;
	}
	if ( entity->IsType( jkxJedi::Type ) ) {
		powerLevel = jkx::AbsorbConversion( *entity, powerLevel, 15 );
		if ( !powerLevel ) {
			return true;
		}
		return static_cast<jkxJedi *>( entity )->ReceiveForceThrow( *player, pull, powerLevel );
	}
	if ( entity->IsType( jkxNPC::Type ) ) {
		jkxNPC &npc = *static_cast<jkxNPC *>( entity );
		npc.ApplyThrowVelocity( *player, npc, pull, powerLevel );
		return true;
	}
	idPhysics	*physics   = entity->GetPhysics( );
	const idVec3 center	   = physics->GetAbsBounds( ).GetCenter( );
	idVec3		 direction = center - player->GetPhysics( )->GetOrigin( );
	if ( pull ) {
		direction = -direction;
	}
	if ( direction.Normalize( ) == 0.0f ) {
		return false;
	}
	direction -= player->GetPhysics( )->GetGravityNormal( ) * 0.3f;
	direction.Normalize( );
	const float	 mass	  = idMath::ClampFloat( 1.0f, 200.0f, physics->GetMass( ) );
	const idVec3 previous = physics->GetLinearVelocity( );
	entity->ApplyImpulse( player, 0, center, direction * ( 200.0f + 100.0f * powerLevel ) * mass );
	return previous != physics->GetLinearVelocity( );
}

static bool CanUseJK2Force( idPlayer *player ) {
	const rvVehicle *ride = player->GetVehicleController( ).GetVehicle( );
	if ( player->IsInVehicle( ) &&
		 ( !ride || !jkx::MountedForceSP( jkx::AcademyForce( *player ), ride->IsType( jkxMount::Type ),
										  ride->spawnArgs.GetInt( "veh_numHands" ) ) ) ) {
		return false;
	}
	return player->health > 0 && !player->noclip && !player->spectating && !player->IsHidden( ) &&
		   !gameLocal.inCinematic && gameLocal.GetCamera( ) == NULL && player->GetPrivateCameraView( ) == NULL &&
		   !player->GuiActive( );
}

static void StartJK2ForceGesture( idPlayer &player, const char *clip, int weaponHold ) {
	player.spawnArgs.Set( "force_pose", clip );
	player.spawnArgs.SetInt( "force_pose_start", gameLocal.time );
	player.spawnArgs.SetInt( "force_weapon_until", gameLocal.time + weaponHold );
}

static void ForceThrow( idPlayer *player, bool pull ) {
	if ( !CanUseJK2Force( player ) || player->spawnArgs.GetInt( "leanofs" ) ||
		 jkx::ForceStartBlockedSP( *player, jkx::forceActionSP_t::PushPull ) ||
		 gameLocal.time < player->spawnArgs.GetInt( "force_throw_ready" ) ) {
		return;
	}
	const char *powerLevelKey = pull ? "force_pull_level" : "force_push_level";
	const int	powerLevel	  = idMath::ClampInt( 0, 3, player->spawnArgs.GetInt( powerLevelKey ) );
	const int	energy		  = GetForcePower( player->spawnArgs );
	if ( !jkxSaberMoveController::AllowForceThrow( *player, pull, powerLevel ) || powerLevel == 0 ||
		 energy < JK2_FORCE_THROW_COST ) {
		if ( powerLevel > 0 && energy < JK2_FORCE_THROW_COST ) {
			player->classicSelector.forceFlashTime = gameLocal.time + 1600;
		}
		return;
	}
	// Raven ForceThrow uses direct aim for narrow ranks and a cone for the rest.
	static const float pushCones[] = { 1.0f, 1.0f, 0.8f, 0.6f };
	static const float pullCones[] = { 1.0f, 1.0f, 1.0f, 0.8f };
	const float		   range	   = jk2::ThrowRadius( powerLevel );
	const float		   cone		   = pull ? pullCones[ powerLevel ] : pushCones[ powerLevel ];
	const idVec3	   eye		   = player->GetEyePosition( );
	const idVec3	   forward	   = player->viewAngles.ToForward( );
	trace_t			   trace;
	int				   moved = 0;
	// Retail starts the cast even when there is no eligible receiver.
	if ( player->weapon && player->weapon->IsType( jkxWeaponSaber::Type ) ) {
		static_cast<jkxWeaponSaber *>( player->weapon )->InterruptMoveForForceThrow( );
	}
	StartJK2ForceGesture( *player, pull ? "BOTH_FORCEPULL" : "BOTH_FORCEPUSH", pull ? 200 : 650 );
	const int castAnim = player->GetAnimator( )->GetAnim( pull ? "BOTH_FORCEPULL" : "BOTH_FORCEPUSH" );
	player->spawnArgs.SetInt( "forcePushUntil", gameLocal.time + player->GetAnimator( )->AnimLength( castAnim ) + 500 );
	jkxJedi::ReactToProtectedThrowTargets( *player, pull, range );
	const idVec3 origin = player->GetPhysics( )->GetOrigin( ) - player->GetPhysics( )->GetGravityNormal( ) * 24;
	if ( cone >= 1.0f ) {
		gameLocal.TracePoint( player, trace, eye, eye + forward * range, MASK_SHOT_BOUNDINGBOX, player );
		idEntity *target = trace.fraction < 1.0f && trace.c.entityNum >= 0 && trace.c.entityNum < ENTITYNUM_MAX_NORMAL
							   ? gameLocal.entities[ trace.c.entityNum ]
							   : NULL;
		target			 = FindAimedLooseTarget( eye, forward, range * trace.fraction, target );
		if ( target && target->IsType( idDoor::Type ) ) {
			jkx::ForceDoor( *player, origin, eye, forward, range, cone, pull, powerLevel, target );
		} else if ( ForceThrowable( *player, target, pull, powerLevel ) &&
					ApplyForceThrow( player, target, pull, powerLevel ) ) {
			moved = 1;
		}
	} else {
		int traces = 0;
		if ( jkx::ForceDoor( *player, origin, eye, forward, range, cone, pull, powerLevel ) ) {
			++moved;
		}
		// Raven collects push_list before applying impulses. Do not pull a
		// weapon a second time when this very cast spawns it in a later slot.
		idStaticList<idEntityPtr<idEntity>, 16> receivers;
		for ( int i = 0; i < ENTITYNUM_MAX_NORMAL && traces < 64 && receivers.Num( ) + moved < 16; ++i ) {
			idEntity *target = gameLocal.entities[ i ];
			if ( !ForceThrowable( *player, target, pull, powerLevel ) ) {
				continue;
			}
			const idVec3 center	   = target->GetPhysics( )->GetAbsBounds( ).GetCenter( );
			idVec3		 direction = center - eye;
			const float	 distance  = direction.Normalize( );
			if ( distance > range || direction * forward < cone ) {
				continue;
			}
			++traces;
			gameLocal.TracePoint( player, trace, eye, center, MASK_SHOT_BOUNDINGBOX, player );
			if ( trace.fraction == 1.0f || trace.c.entityNum == target->entityNumber ) {
				if ( pull ) {
					*receivers.Alloc( ) = target;
				} else if ( ApplyForceThrow( player, target, false, powerLevel ) ) {
					++moved;
				}
			}
		}
		for ( int i = 0; i < receivers.Num( ); ++i ) {
			if ( receivers[ i ].GetEntity( ) ) {
				ApplyForceThrow( player, receivers[ i ].GetEntity( ), pull, powerLevel );
			}
		}
	}

	{
		if ( !gameLocal.isMultiplayer && gameRenderWorld ) {
			gameRenderWorld->AddWindImpulse(
				{ eye, forward, range, 1.1f, gameLocal.time, -1, pull ? WIND_PULL : WIND_PUSH } );
		}
		SpendForcePower( player->spawnArgs, energy - JK2_FORCE_THROW_COST );
		player->spawnArgs.SetInt( "force_throw_ready", gameLocal.time + JK2_FORCE_THROW_COOLDOWN );
		jkxCampaign::RecordPower( *player, pull ? "pull" : "push" );
		jkx::PlayForceCue( *player, pull ? "snd_pull" : "snd_push" );
	}
}
