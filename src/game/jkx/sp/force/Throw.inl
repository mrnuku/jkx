// Copyright (C) 2026 JKX
#include "../../force/Door.h"
#include "../../ai/NPC.h"
#include "Gesture.h"
#include "ThrowActor.h"
#include "ThrowPose.h"
#include "../../jk3sp/force/ScriptThrow.h"

static bool StaticCasterSP( const idActor &player, const idEntity &entity, bool pull ) {
	const char *filter = entity.spawnArgs.GetString( "NPC_targetname" );
	if ( !jkx::AcademyForce( player ) || !*filter ) {
		return true;
	}
	const char *name = player.spawnArgs.GetString( "source_targetname" );
	// Raven checks targetname for both but compares NPC_targetname on Pull.
	return *name && !idStr::Icmp( filter, pull ? player.spawnArgs.GetString( "NPC_targetname" ) : name );
}

static bool ForceThrowable( idActor &player, idEntity *entity, bool pull, int rank, idEntity *aimed ) {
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
		if ( *jkx::SecurityKeyName( entity->spawnArgs ) &&
			 ( !pull || !player.IsType( idPlayer::Type ) || entity != aimed ) ) {
			return false;
		}
	}
	if ( IsLooseForceTarget( *entity ) ) {
		return true;
	}
	if ( entity->IsType( idActor::Type ) ) {
		return jkxNPC::CanThrowActorSP( player, *static_cast<idActor *>( entity ), pull, rank );
	}
	if ( entity->IsType( jkxGlass::Type ) ) {
		return entity->fl.takedamage;
	}
	return jkx::ForceStatic( *entity, pull ) && StaticCasterSP( player, *entity, pull ) &&
		   ( !jkx::AcademyForce( player ) || !( entity->spawnArgs.GetInt( "source_spawnflags" ) & 32 ) );
}

bool jkx::ApplyThrowObjectSP( idActor &caster, idEntity &target, bool pull, int powerLevel, const idVec3 &forward ) {
	idEntity *entity = &target;
	if ( entity->IsType( idProjectile::Type ) ) {
		return ThrowMissileSP( caster, *static_cast<idProjectile *>( entity ), pull, powerLevel );
	}
	if ( entity->IsType( jkxGlass::Type ) ) {
		const idVec3 eye = caster.GetEyePosition( );
		trace_t		 trace;
		gameLocal.TracePoint( &caster, trace, eye, eye + forward * jk2::ThrowRadius( powerLevel ),
							  MASK_SHOT_BOUNDINGBOX, &caster );
		if ( trace.fraction <= 0.0f || trace.fraction >= 1.0f || gameLocal.GetTraceEntity( trace ) != entity ) {
			return false;
		}
		idVec3	  dir	 = pull ? eye - trace.endpos : trace.endpos - eye;
		const int damage = int( Max( 200.0f, 800.0f - dir.Normalize( ) ) );
		entity->ApplyDamage( &caster, &caster, dir * damage, damage, INVALID_JOINT );
		return true;
	}
	if ( jkx::ForceStatic( *entity, pull ) ) {
		entity->ProcessEvent( &EV_Activate, &caster );
		return true;
	}
	if ( IsLooseForceTarget( *entity ) ) {
		return ThrowLooseTarget( caster, *entity, pull, powerLevel );
	}
	return false;
}

static bool ApplyForceThrow( idPlayer *player, idEntity *entity, bool pull, int powerLevel ) {
	if ( !entity->IsType( idActor::Type ) || IsLooseForceTarget( *entity ) ) {
		return jkx::ApplyThrowObjectSP( *player, *entity, pull, powerLevel, player->viewAngles.ToForward( ) );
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

bool AllowThrowPoseSP( idActor &actor, bool pull, int rank ) {
	if ( AcademyForce( actor ) && actor.spawnArgs.GetInt( "pullAttackUntil" ) > gameLocal.time ) {
		return false;
	}
	if ( actor.IsType( idPlayer::Type ) &&
		 ( static_cast<idPlayer &>( actor ).IsZoomed( ) || actor.spawnArgs.GetBool( "binoculars_active" ) ||
		   actor.spawnArgs.GetBool( "goggles_active" ) ) ) {
		return false;
	}
	if ( !jkxSaberMoveController::AllowForceThrow( actor, pull, rank ) ) {
		return false;
	}
	const idAnimBlend &legs	 = *actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
	const idAnimBlend &torso = *actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO );
	return !FaceDownThrowSP( legs.AnimFullName( ), torso.AnimFullName( ), torso.GetEndTime( ) - gameLocal.time );
}

void InterruptForceSaberSP( idActor &actor ) {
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

idEntity *jkx::AimThrowSP( idActor &caster, const idVec3 &eye, const idVec3 &forward, float range ) {
	trace_t trace;
	gameLocal.TracePoint( &caster, trace, eye, eye + forward * range, MASK_SHOT_BOUNDINGBOX | MASK_OPAQUE, &caster );
	idEntity *hit = trace.fraction < 1.0f ? gameLocal.GetTraceEntity( trace ) : NULL;
	return FindAimedLooseTarget( eye, forward, range * trace.fraction, hit );
}

int jkx::GatherThrowSP( idActor &caster, bool pull, int powerLevel, bool fake, idEntity *aimed, const idVec3 &forward,
						idList<idEntityPtr<idEntity>> &receivers ) {
	const bool	 academy = jkx::AcademyForce( caster );
	const float	 range	 = jk2::ThrowRadius( powerLevel );
	const float	 cone	 = jkx::ThrowAimConeSP( pull, powerLevel );
	const idVec3 eye	 = caster.GetEyePosition( );
	const idVec3 origin	 = caster.GetPhysics( )->GetOrigin( ) - caster.GetPhysics( )->GetGravityNormal( ) * 24;
	trace_t		 trace;
	const bool	 solitary = academy && aimed && ( aimed->spawnArgs.GetInt( "source_spawnflags" ) & 32 ) &&
							( jkx::ForceStatic( *aimed, false ) || jkx::ForceStatic( *aimed, true ) ) &&
							StaticCasterSP( caster, *aimed, false );
	if ( solitary ) {
		// Academy's SOLITARY brush consumes the whole cast, including the
		// missile cone, even if this direction cannot operate the brush.
		if ( !fake && jkx::ForceStatic( *aimed, pull ) && StaticCasterSP( caster, *aimed, pull ) ) {
			aimed->ProcessEvent( &EV_Activate, &caster );
		}
		return 1;
	} else {
		// SCF_NO_FORCE makes a saber user brace in the broad phase, before
		// aim or visibility. SOLITARY and pull-attack paths skip this scan.
		jkxJedi::ReactToProtectedThrowTargets( caster, pull, range );
		// Collect the complete list before a disarm can spawn another weapon
		// or a scripted receiver can remove an entity in a later slot.
		const pvsHandle_t pvs = gameLocal.pvs.SetupCurrentPVS( eye );
		for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
			idEntity *target = gameLocal.entities[ i ];
			if ( !target ) {
				continue;
			}
			const bool missile = target->IsType( idProjectile::Type );
			const bool gripped = !pull && caster.spawnArgs.GetInt( "force_grip_until" ) > gameLocal.time &&
								 caster.spawnArgs.GetInt( "force_grip_owner" ) == gameLocal.GetSpawnId( target );
			const bool drained = !pull && academy &&
								 caster.spawnArgs.GetInt( "force_drain_grabbed" ) > gameLocal.time &&
								 target->spawnArgs.GetInt( "force_drain_target" ) == gameLocal.GetSpawnId( &caster );
			if ( cone >= 1.0f && target != aimed && !missile && !gripped && !drained ) {
				continue;
			}
			if ( !ForceThrowable( caster, target, pull, powerLevel, aimed ) ) {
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
				gameLocal.TracePoint( &caster, trace, eye, center, MASK_OPAQUE | CONTENTS_SOLID, &caster );
				if ( trace.fraction < 1.0f && gameLocal.GetTraceEntity( trace ) != target ) {
					continue;
				}
			}
			receivers.Alloc( ) = target;
		}
		gameLocal.pvs.FreeCurrentPVS( pvs );
		if ( !fake && ( cone < 1.0f || ( aimed && aimed->IsType( idDoor::Type ) ) ) ) {
			if ( jkx::ForceDoor( caster, origin, eye, forward, range, cone, pull, powerLevel, aimed ) ) {
				return receivers.Num( ) + 1;
			}
		}
	}
	return receivers.Num( );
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
	if ( !jkx::AllowThrowPoseSP( *player, pull, powerLevel ) || powerLevel == 0 || energy < jkx::THROW_BASE_COST_SP ) {
		if ( powerLevel > 0 && energy < jkx::THROW_BASE_COST_SP ) {
			player->classicSelector.forceFlashTime = gameLocal.time + 1600;
		}
		return;
	}
	// Raven ForceThrow uses direct aim for narrow ranks and a cone for the rest.
	const float	 range	 = jk2::ThrowRadius( powerLevel );
	const idVec3 eye	 = player->GetEyePosition( );
	const idVec3 forward = player->viewAngles.ToForward( );
	// Retail starts the cast even when there is no eligible receiver.
	StartJK2ForceGesture( *player, pull ? "BOTH_FORCEPULL" : "BOTH_FORCEPUSH", pull ? 200 : 650 );
	const int castAnim = player->GetAnimator( )->GetAnim( pull ? "BOTH_FORCEPULL" : "BOTH_FORCEPUSH" );
	player->spawnArgs.SetInt( "forcePushUntil", gameLocal.time + player->GetAnimator( )->AnimLength( castAnim ) + 500 );
	idEntity  *aimed   = jkx::AimThrowSP( *player, eye, forward, range );
	const bool academy = jkx::AcademyForce( *player );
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
	idList<idEntityPtr<idEntity>> receivers;
	const int count = jkx::GatherThrowSP( *player, pull, powerLevel, fake, aimed, forward, receivers );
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

	{
		if ( !fake && !gameLocal.isMultiplayer && gameRenderWorld ) {
			gameRenderWorld->AddWindImpulse(
				{ eye, forward, range, 1.1f, gameLocal.time, -1, pull ? WIND_PULL : WIND_PUSH } );
		}
		SpendForcePower( player->spawnArgs, energy - jkx::ThrowCostSP( pull, powerLevel, count ) );
		player->spawnArgs.SetInt( "force_throw_ready",
								  gameLocal.time +
									  jkx::ThrowDebounceSP( false, player->GetAnimator( )->AnimLength( castAnim ) ) );
		jkx::RecordPower( *player, pull ? "pull" : "push" );
		jkx::PlayForceCue( *player, pull ? "snd_pull" : "snd_push" );
	}
}
