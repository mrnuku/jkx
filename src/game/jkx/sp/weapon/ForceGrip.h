// Copyright (C) 2026 JKX
#pragma once

#include "../../weapon/ForceSpeed.h"
#include "../../weapon/JK2CombatPolicy.h"
#include "../../weapon/WeaponFire.h"
#include "../LookEnemy.h"
#include "../force/ForceTarget.h"
#include "../../force/Powers.h"

namespace jkx {

inline idVec3 GripJoint( idActor &actor, const char *name ) {
	const jointHandle_t joint = actor.GetAnimator( )->GetJointHandle( name );
	idVec3				point;
	idMat3				axis;
	if ( joint != INVALID_JOINT && actor.GetJointWorldTransform( joint, gameLocal.time, point, axis ) ) {
		return point;
	}
	return actor.GetEyePosition( );
}

inline void StartGripHold( idActor &caster, idActor &target ) {
	const idVec3 anchor = GripJoint( target, "cranium" ) - target.GetPhysics( )->GetGravityNormal( ) * 48.0f;
	caster.spawnArgs.SetVector( "force_grip_anchor", anchor );
	target.spawnArgs.SetInt( "force_grip_owner", gameLocal.GetSpawnId( &caster ) );
	SetForceLookTarget( caster, target );
	target.spawnArgs.Delete( "gripRecoveryUntil" );
	target.spawnArgs.Delete( "gripTorsoUntil" );
	target.spawnArgs.Delete( "gripTurnTime" );
}

inline void GripVictimPose( idActor &target, int rank ) {
	const weapon_t equipped = jkxWeaponFire::Equipped( target );
	const bool	   unarmed	= equipped == weapon_t::WP_NONE || equipped == weapon_t::WP_MELEE;
	const char	  *clip		= unarmed ? "BOTH_CHOKE1" : "BOTH_CHOKE3";
	idAnimator	  *animator = target.GetAnimator( );
	const int	   anim		= target.GetAnim( ANIMCHANNEL_TORSO, clip );
	if ( !anim ) {
		return;
	}
	const idAnimBlend *torso = animator->CurrentAnim( ANIMCHANNEL_TORSO );
	if ( torso->AnimNum( ) != anim ) {
		animator->PlayAnim( ANIMCHANNEL_TORSO, anim, gameLocal.time, 100 );
	}
	if ( rank > 1 ) {
		const idAnimBlend *legs = animator->CurrentAnim( ANIMCHANNEL_LEGS );
		if ( legs->AnimNum( ) != anim || legs->GetStartTime( ) != torso->GetStartTime( ) ) {
			animator->SyncAnimChannels( ANIMCHANNEL_LEGS, ANIMCHANNEL_TORSO, gameLocal.time, 100 );
		}
	}
}

inline float ForceFacingSP( idVec3 direction, const idAngles &view ) {
	direction.z = 0.0f;
	direction.Normalize( );
	return direction * idAngles( 0.0f, view.yaw, 0.0f ).ToForward( );
}

inline bool GripKeyCarrier( const idEntity &target ) {
	return *target.spawnArgs.GetString( "message" ) || *target.spawnArgs.GetString( "def_security_key" );
}

// WP_ForcePowerRun aims from the posed left hand and measures displacement at the target's head.
inline bool UpdateGripHold( idActor &caster, idActor &target, int rank, const idAngles &view ) {
	idVec3 velocity = vec3_zero;
	if ( rank > 1 ) {
		const idVec3 hand	   = GripJoint( caster, "lhand" );
		const idVec3 head	   = GripJoint( target, "cranium" );
		const idVec3 direction = head - hand;
		const float	 distance  = direction.Length( );
		if ( !KeepGripSP( rank, ForceFacingSP( direction, view ), distance ) ) {
			return false;
		}
		const bool academy = AcademyForce( caster );
		if ( academy ) {
			// Academy drops a lifted victim when solid cover separates the
			// hand and head. A bystander crossing the line does not break it.
			trace_t trace;
			gameLocal.TracePoint( &caster, trace, hand, head, MASK_OPAQUE | CONTENTS_SOLID, NULL );
			if ( trace.fraction < 1.0f ) {
				return false;
			}
		}
		idAngles angles = view;
		angles.pitch -= 10.0f;
		const idVec3 aim = angles.ToForward( );
		if ( rank == 2 || ( academy && ( GripKeyCarrier( target ) || target.fl.noknockback ) ) ) {
			velocity = caster.spawnArgs.GetVector( "force_grip_anchor" ) - head;
		} else {
			velocity		   = hand + aim * idMath::ClampFloat( 128.0f, 256.0f, distance ) - head;
			const float offset = velocity.Normalize( );
			velocity *= academy ? GripCarrySpeedJK3( offset ) : jk2::GripCarrySpeed( offset );
		}
		if ( target.IsType( idAI::Type ) ) {
			target.spawnArgs.SetAngles( "gripFacing", ( -aim ).ToAngles( ) );
		}
	}
	SetForceLookTarget( caster, target );
	target.spawnArgs.SetVector( "force_grip_velocity", velocity );
	target.spawnArgs.SetInt( "gripRank", rank );
	GripVictimPose( target, rank );
	target.SetPainDebounceTime( gameLocal.time + 2000 );
	if ( target.spawnArgs.GetBool( "saber_active" ) ) {
		target.spawnArgs.SetBool( "saber_active", false );
	}
	return true;
}

// NPC_UpdateAngles consumes one 50 ms command at a time, on both axes.
inline bool TurnGrippedNPC( idAI &target, float turnRate, float &yaw, float &pitch ) {
	const int due = target.spawnArgs.GetInt( "gripTurnTime" );
	if ( !target.spawnArgs.FindKey( "gripFacing" ) || gameLocal.time < due ) {
		return false;
	}
	const float	   speedScale = jkx::ForceMovementRate( target );
	const float	   step		  = ( 60.0f + turnRate * speedScale * 3.0f ) * 0.05f;
	const idAngles desired	  = target.spawnArgs.GetAngles( "gripFacing" );
	yaw = idMath::AngleNormalize180( yaw + idMath::ClampFloat( -step, step, idMath::AngleDelta( desired.yaw, yaw ) ) );
	pitch = idMath::AngleNormalize180( pitch +
									   idMath::ClampFloat( -step, step, idMath::AngleDelta( desired.pitch, pitch ) ) );
	target.spawnArgs.SetInt( "gripTurnTime", due > 0 && gameLocal.time - due < 50 ? due + 50 : gameLocal.time + 50 );
	return true;
}

// A grip can replace a full-body saber animation while its native channels are disabled.
inline void RecoverPlayerGripPose( idPlayer &player, idAnimState &legs, idAnimState &torso ) {
	const int recovery = player.spawnArgs.GetInt( "gripRecoveryUntil" );
	if ( !recovery || gameLocal.inCinematic || player.spawnArgs.GetBool( "script_player_locked" ) ) {
		return;
	}
	idAnimator *animator = player.GetAnimator( );
	if ( legs.Disabled( ) &&
		 idStr::Icmpn( animator->CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ), "BOTH_CHOKE", 10 ) == 0 ) {
		legs.Enable( 2 );
	}
	if ( torso.Disabled( ) && gameLocal.time >= player.spawnArgs.GetInt( "gripTorsoUntil" ) &&
		 idStr::Icmpn( animator->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ), "BOTH_CHOKE", 10 ) == 0 ) {
		torso.Enable( 2 );
	}
	if ( gameLocal.time >= recovery ) {
		player.spawnArgs.Delete( "gripRecoveryUntil" );
		player.spawnArgs.Delete( "gripTorsoUntil" );
	}
}

inline void ReleaseGripHold( idEntity &target, int rank ) {
	if ( rank > 1 ) {
		idVec3 velocity = target.GetPhysics( )->GetLinearVelocity( );
		velocity.Truncate( 500.0f );
		target.GetPhysics( )->SetLinearVelocity( velocity );
	}
	if ( target.health > 0 && target.IsType( idActor::Type ) ) {
		const bool saber	= jkxWeaponFire::Equipped( target ) == jkx::weapon_t::WP_SABER;
		const int  recovery = target.spawnArgs.GetBool( "gripEscapedByPush" ) ? 0 : rank * ( saber ? 200 : 500 );
		target.spawnArgs.SetInt( "gripRecoveryUntil", gameLocal.time + recovery );
		const idAnimBlend *torso = static_cast<idActor &>( target ).GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO );
		if ( idStr::Icmpn( torso->AnimFullName( ), "BOTH_CHOKE", 10 ) == 0 ) {
			const int remaining = torso->GetEndTime( ) < 0 ? recovery : torso->GetEndTime( ) - gameLocal.time;
			const int until		= gameLocal.time + idMath::ClampInt( 0, recovery, remaining );
			target.spawnArgs.SetInt( "gripTorsoUntil", until );
			const idAnimBlend *legs = static_cast<idActor &>( target ).GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
			if ( recovery && target.IsType( idAI::Type ) && !idStr::Icmpn( legs->AnimFullName( ), "BOTH_CHOKE", 10 ) ) {
				static_cast<idActor &>( target ).SetPainDebounceTime( until );
			}
		}
	}
	target.spawnArgs.Delete( "gripEscapedByPush" );
	target.spawnArgs.Delete( "gripRank" );
	target.spawnArgs.Delete( "gripFacing" );
	target.spawnArgs.Delete( "gripTurnTime" );
	target.spawnArgs.Delete( "force_grip_velocity" );
	target.spawnArgs.Delete( "force_grip_owner" );
	target.spawnArgs.Delete( "force_grip_until" );
}

} // namespace jkx
