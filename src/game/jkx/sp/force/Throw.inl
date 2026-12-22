#include "../../force/Door.h"
#include "Gesture.h"
#include "ThrowActor.h"
#include "../../jk3sp/force/ScriptThrow.h"

static bool StaticCasterSP( const idPlayer &player, const idEntity &entity, bool pull ) {
	const char *filter = entity.spawnArgs.GetString( "NPC_targetname" );
	if ( !jkx::AcademyForce( player ) || !*filter ) {
		return true;
	}
	const char *name = player.spawnArgs.GetString( "source_targetname" );
	// Raven checks targetname for both but compares NPC_targetname on Pull.
	return *name && !idStr::Icmp( filter, pull ? player.spawnArgs.GetString( "NPC_targetname" ) : name );
}

static bool ForceThrowable( idPlayer &player, idEntity *entity, bool pull, int rank, idEntity *aimed ) {
	if ( !entity || entity == &player || entity->IsHidden( ) || entity->GetInstance( ) != player.GetInstance( ) ||
		 entity->GetBindMaster( ) || entity->spawnArgs.GetBool( "force_immune" ) ||
		 entity->spawnArgs.GetBool( "no_force" ) ) {
		return false;
	}
	if ( entity->IsType( idProjectile::Type ) ) {
		return ForceMissileSP( player, *static_cast<idProjectile *>( entity ) );
	}
	if ( entity->IsType( idItem::Type ) ) {
		if ( entity->spawnArgs.FindKey( "rack_parent" ) && !pull ) {
			return false;
		}
		if ( *jkx::SecurityKeyName( entity->spawnArgs ) && ( !pull || entity != aimed ) ) {
			return false;
		}
	}
	if ( IsLooseForceTarget( *entity ) ) {
		return true;
	}
	if ( entity->IsType( jkxNPC::Type ) ) {
		return jkxNPC::CanThrowActorSP( player, *static_cast<jkxNPC *>( entity ), pull, rank );
	}
	if ( entity->IsType( jkxGlass::Type ) ) {
		return entity->fl.takedamage;
	}
	return jkx::ForceStatic( *entity, pull ) && StaticCasterSP( player, *entity, pull ) &&
		   ( !jkx::AcademyForce( player ) || !( entity->spawnArgs.GetInt( "source_spawnflags" ) & 32 ) );
}

static bool ApplyForceThrow( idPlayer *player, idEntity *entity, bool pull, int powerLevel ) {
	if ( entity->IsType( idProjectile::Type ) ) {
		return ThrowMissileSP( *player, *static_cast<idProjectile *>( entity ), pull, powerLevel );
	}
	if ( entity->IsType( jkxGlass::Type ) ) {
		const idVec3 eye = player->GetEyePosition( );
		trace_t		 trace;
		gameLocal.TracePoint( player, trace, eye,
							  eye + player->viewAngles.ToForward( ) * jk2::ThrowRadius( powerLevel ),
							  MASK_SHOT_BOUNDINGBOX, player );
		if ( trace.fraction <= 0.0f || trace.fraction >= 1.0f || gameLocal.GetTraceEntity( trace ) != entity ) {
			return false;
		}
		idVec3	  dir	 = pull ? eye - trace.endpos : trace.endpos - eye;
		const int damage = int( Max( 200.0f, 800.0f - dir.Normalize( ) ) );
		entity->ApplyDamage( player, player, dir * damage, damage, INVALID_JOINT );
		return true;
	}
	if ( jkx::ForceStatic( *entity, pull ) ) {
		entity->ProcessEvent( &EV_Activate, player );
		return true;
	}
	if ( IsLooseForceTarget( *entity ) ) {
		return ThrowLooseTarget( *player, *entity, pull, powerLevel );
	}
	if ( entity->IsType( jkxStormtrooper::Type ) && static_cast<jkxStormtrooper *>( entity )->ForceThrowReceiver( ) ) {
		static_cast<jkxStormtrooper *>( entity )->ReceiveForceThrow( *player, pull, powerLevel );
		return true;
	}
	if ( entity->IsType( jkxJedi::Type ) ) {
		return static_cast<jkxJedi *>( entity )->ReceiveForceThrow( *player, pull, powerLevel );
	}
	if ( entity->IsType( jkxNPC::Type ) ) {
		jkxNPC &npc = *static_cast<jkxNPC *>( entity );
		npc.ApplyThrowVelocity( *player, npc, pull, powerLevel );
		return true;
	}
	return false;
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

namespace jkx {
static void ClearForcePoseSP( idPlayer &player ) {
	player.spawnArgs.Delete( "force_pose" );
	player.spawnArgs.Delete( "force_pose_active" );
	player.spawnArgs.Delete( "force_pose_start" );
	player.spawnArgs.Delete( "force_pose_played" );
	player.spawnArgs.Delete( "force_grip_pose" );
}

static void InterruptForceSaberSP( idActor &actor ) {
	// Raven resets the current and bounce moves to LS_READY so an
	// unfinished attack cannot continue through the casting animation.
	if ( actor.IsType( jkxJedi::Type ) ) {
		static_cast<jkxJedi &>( actor ).HeldMoves( ).Reset( );
		return;
	}
	if ( !actor.IsType( idPlayer::Type ) ) {
		return;
	}
	idPlayer &player = static_cast<idPlayer &>( actor );
	if ( player.weapon && player.weapon->IsType( jkxWeaponSaber::Type ) ) {
		static_cast<jkxWeaponSaber *>( player.weapon )->InterruptMoveForForceThrow( );
	}
}
}

static void StartJK2ForceGesture( idPlayer &player, const char *clip, int weaponHold ) {
	if ( !idStr::Cmp( clip, "BOTH_FORCEGRIP_HOLD" ) || !idStr::Cmp( clip, "BOTH_FORCEPUSH" ) ||
		 !idStr::Cmp( clip, "BOTH_FORCEPULL" ) || !idStr::Cmp( clip, "BOTH_MINDTRICK1" ) ||
		 !idStr::Cmp( clip, "BOTH_MINDTRICK2" ) ) {
		jkx::InterruptForceSaberSP( player );
	}
	player.spawnArgs.Set( "force_pose", clip );
	player.spawnArgs.SetInt( "force_pose_start", gameLocal.time );
	// An animation-only request (including release) preserves weaponTime.
	if ( weaponHold > 0 ) {
		player.spawnArgs.SetInt( "force_weapon_until", gameLocal.time + weaponHold );
	}
}

static void ForceThrow( idPlayer *player, bool pull, bool fake = false ) {
	if ( !CanUseJK2Force( player ) || player->spawnArgs.GetInt( "leanofs" ) ||
		 jkx::ForceStartBlockedSP( *player, pull ? jkx::forceActionSP_t::Pull : jkx::forceActionSP_t::Push ) ||
		 gameLocal.time < player->spawnArgs.GetInt( "force_throw_ready" ) ) {
		return;
	}
	const char *powerLevelKey = pull ? "force_pull_level" : "force_push_level";
	const int	powerLevel	  = idMath::ClampInt( 0, 3, player->spawnArgs.GetInt( powerLevelKey ) );
	const int	energy		  = CampaignForcePower( *player );
	if ( !jkxSaberMoveController::AllowForceThrow( *player, pull, powerLevel ) || powerLevel == 0 ||
		 energy < JK2_FORCE_THROW_COST ) {
		if ( powerLevel > 0 && energy < JK2_FORCE_THROW_COST ) {
			player->classicSelector.forceFlashTime = gameLocal.time + 1600;
		}
		return;
	}
	// Raven ForceThrow uses direct aim for narrow ranks and a cone for the rest.
	const float		   range	   = jk2::ThrowRadius( powerLevel );
	const float		   cone		   = jkx::ThrowAimConeSP( pull, powerLevel );
	const idVec3	   eye		   = player->GetEyePosition( );
	const idVec3	   forward	   = player->viewAngles.ToForward( );
	trace_t			   trace;
	// Retail starts the cast even when there is no eligible receiver.
	StartJK2ForceGesture( *player, pull ? "BOTH_FORCEPULL" : "BOTH_FORCEPUSH", pull ? 200 : 650 );
	const int castAnim = player->GetAnimator( )->GetAnim( pull ? "BOTH_FORCEPULL" : "BOTH_FORCEPUSH" );
	player->spawnArgs.SetInt( "forcePushUntil", gameLocal.time + player->GetAnimator( )->AnimLength( castAnim ) + 500 );
	jkxJedi::ReactToProtectedThrowTargets( *player, pull, range );
	const idVec3 origin = player->GetPhysics( )->GetOrigin( ) - player->GetPhysics( )->GetGravityNormal( ) * 24;
	gameLocal.TracePoint( player, trace, eye, eye + forward * range, MASK_SHOT_BOUNDINGBOX | MASK_OPAQUE, player );
	idEntity  *hit		= trace.fraction < 1.0f ? gameLocal.GetTraceEntity( trace ) : NULL;
	idEntity  *aimed	= FindAimedLooseTarget( eye, forward, range * trace.fraction, hit );
	const bool academy	= jkx::AcademyForce( *player );
	// ForceThrow reserves the crosshair target before evaluating the cone.
	// PM_CheckPullAttack validates the pair on the next weapon command.
	if ( academy && !fake && pull && powerLevel >= 3 && aimed && player->weapon &&
		 player->weapon->IsType( jkxWeaponSaber::Type ) &&
		 ( cvarSystem->GetCVarBool( "g_saberNewControlScheme" ) ? player->usercmd.flags & UCF_FORCE_FOCUS
																: player->usercmd.buttons & BUTTON_ATTACK ) &&
		 ForceThrowable( *player, aimed, pull, powerLevel, aimed ) ) {
		player->spawnArgs.SetInt( "pullAttackReady", gameLocal.time + 100 );
		player->spawnArgs.SetInt( "pullAttackTarget", gameLocal.GetSpawnId( aimed ) );
		player->spawnArgs.SetInt( "force_throw_ready", gameLocal.time + 100 );
		jkx::PlayForceCue( *player, "snd_pull" );
		return;
	}
	const bool solitary = academy && aimed && ( aimed->spawnArgs.GetInt( "source_spawnflags" ) & 32 ) &&
						  ( jkx::ForceStatic( *aimed, false ) || jkx::ForceStatic( *aimed, true ) ) &&
						  StaticCasterSP( *player, *aimed, false );
	if ( solitary ) {
		// Academy's SOLITARY brush consumes the whole cast, including the
		// missile cone, even if this direction cannot operate the brush.
		if ( !fake && jkx::ForceStatic( *aimed, pull ) && StaticCasterSP( *player, *aimed, pull ) ) {
			aimed->ProcessEvent( &EV_Activate, player );
		}
	} else {
		// Collect the complete list before a disarm can spawn another weapon
		// or a scripted receiver can remove an entity in a later slot.
		idList<idEntityPtr<idEntity>> receivers;
		const pvsHandle_t			  pvs = gameLocal.pvs.SetupCurrentPVS( eye );
		for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
			idEntity *target = gameLocal.entities[ i ];
			if ( !target ) {
				continue;
			}
			const bool missile = target->IsType( idProjectile::Type );
			const bool gripped = !pull && player->spawnArgs.GetInt( "force_grip_until" ) > gameLocal.time &&
								 player->spawnArgs.GetInt( "force_grip_owner" ) == gameLocal.GetSpawnId( target );
			const bool drained = !pull && academy &&
								 player->spawnArgs.GetInt( "force_drain_grabbed" ) > gameLocal.time &&
								 target->spawnArgs.GetInt( "force_drain_target" ) == gameLocal.GetSpawnId( player );
			if ( cone >= 1.0f && target != aimed && !missile && !gripped && !drained ) {
				continue;
			}
			if ( !ForceThrowable( *player, target, pull, powerLevel, aimed ) ) {
				continue;
			}
			const idBounds bounds	 = target->GetPhysics( )->GetAbsBounds( );
			const idVec3   center	 = bounds.GetCenter( );
			const float	   distance	 = bounds.ShortestDistance( origin );
			idVec3		   direction = center - origin;
			direction.Normalize( );
			const float facing = direction * forward;
			if ( missile		? !jkx::MissileConeSP( cone, distance, range, facing )
				 : cone >= 1.0f ? distance >= range
								: !jkx::ThrowConeSP( distance, range, facing, cone, gripped || drained ) ) {
				continue;
			}
			const idClipModel *clip	 = target->GetPhysics( )->GetClipModel( );
			const bool		   brush = clip && !clip->IsTraceModel( ) && !clip->IsRenderModel( );
			if ( !brush && !gameLocal.pvs.InCurrentPVS( pvs, center ) ) {
				continue;
			}
			// Outcast traces ahead only at narrow ranks. Academy always has
			// a forward target and skips the redundant center trace for it.
			if ( target != aimed || ( !academy && cone < 1.0f ) ) {
				gameLocal.TracePoint( player, trace, eye, center, MASK_OPAQUE | CONTENTS_SOLID, player );
				if ( trace.fraction < 1.0f && gameLocal.GetTraceEntity( trace ) != target ) {
					continue;
				}
			}
			receivers.Alloc( ) = target;
		}
		gameLocal.pvs.FreeCurrentPVS( pvs );
		if ( !fake && ( cone < 1.0f || ( aimed && aimed->IsType( idDoor::Type ) ) ) ) {
			jkx::ForceDoor( *player, origin, eye, forward, range, cone, pull, powerLevel, aimed );
		}
		for ( int i = 0; i < receivers.Num( ); ++i ) {
			idEntity *receiver = receivers[ i ].GetEntity( );
			if ( !receiver ) {
				continue;
			}
			if ( fake ) {
				if ( receiver->IsType( jkxNPC::Type ) ) {
					jkxNPC::ResistFakePush( *player, *static_cast<jkxNPC *>( receiver ), powerLevel );
				}
			} else {
				ApplyForceThrow( player, receiver, pull, powerLevel );
			}
		}
	}

	{
		if ( !fake && !gameLocal.isMultiplayer && gameRenderWorld ) {
			gameRenderWorld->AddWindImpulse(
				{ eye, forward, range, 1.1f, gameLocal.time, -1, pull ? WIND_PULL : WIND_PUSH } );
		}
		SpendForcePower( player->spawnArgs, energy - JK2_FORCE_THROW_COST );
		player->spawnArgs.SetInt( "force_throw_ready",
								  gameLocal.time +
									  jkx::ThrowDebounceSP( false, player->GetAnimator( )->AnimLength( castAnim ) ) );
		jkxCampaign::RecordPower( *player, pull ? "pull" : "push" );
		jkx::PlayForceCue( *player, pull ? "snd_pull" : "snd_push" );
	}
}
