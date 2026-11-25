#pragma once

#include "../JK2CombatPolicy.h"
#include "WeaponFire.h"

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
	target.spawnArgs.Delete( "gripRecoveryUntil" );
	target.spawnArgs.Delete( "gripTorsoUntil" );
}

inline void GripVictimPose( idActor &target, int rank ) {
	const bool	unarmed	 = jkxWeaponFire::Equipped( target ) == jk2::weapon_t::WP_NONE;
	const char *clip	 = unarmed ? "BOTH_CHOKE1" : "BOTH_CHOKE3";
	idAnimator *animator = target.GetAnimator( );
	const int	anim	 = target.GetAnim( ANIMCHANNEL_TORSO, clip );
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

// WP_ForcePowerRun aims from the posed left hand and measures displacement at the target's head.
inline bool UpdateGripHold( idActor &caster, idActor &target, int rank, const idAngles &view ) {
	idVec3 velocity = vec3_zero;
	if ( rank > 1 ) {
		const idVec3 hand	   = GripJoint( caster, "lhand" );
		const idVec3 head	   = GripJoint( target, "cranium" );
		idVec3		 direction = head - hand;
		const float	 distance  = direction.Normalize( );
		if ( rank == 2 ) {
			if ( distance > 512.0f || direction * view.ToForward( ) < 0.3f ) {
				return false;
			}
			velocity = caster.spawnArgs.GetVector( "force_grip_anchor" ) - head;
		} else {
			idAngles angles = view;
			angles.pitch -= 10.0f;
			velocity		   = hand + angles.ToForward( ) * idMath::ClampFloat( 128.0f, 256.0f, distance ) - head;
			const float offset = velocity.Normalize( );
			velocity *= jk2::GripCarrySpeed( offset );
		}
	}
	target.spawnArgs.SetVector( "force_grip_velocity", velocity );
	target.spawnArgs.SetInt( "gripRank", rank );
	GripVictimPose( target, rank );
	if ( target.spawnArgs.GetBool( "saber_active" ) ) {
		target.spawnArgs.SetBool( "saber_active", false );
	}
	return true;
}

inline void ReleaseGripHold( idEntity &target, int rank ) {
	if ( rank > 1 ) {
		idVec3 velocity = target.GetPhysics( )->GetLinearVelocity( );
		velocity.Truncate( 500.0f );
		target.GetPhysics( )->SetLinearVelocity( velocity );
	}
	if ( target.health > 0 && target.IsType( idActor::Type ) ) {
		const bool saber	= jkxWeaponFire::Equipped( target ) == jk2::weapon_t::WP_SABER;
		const int  recovery = target.spawnArgs.GetBool( "gripEscapedByPush" ) ? 0 : rank * ( saber ? 200 : 500 );
		target.spawnArgs.SetInt( "gripRecoveryUntil", gameLocal.time + recovery );
		const idAnimBlend *torso = static_cast<idActor &>( target ).GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO );
		if ( idStr::Icmpn( torso->AnimFullName( ), "BOTH_CHOKE", 10 ) == 0 ) {
			const int remaining = torso->GetEndTime( ) < 0 ? recovery : torso->GetEndTime( ) - gameLocal.time;
			target.spawnArgs.SetInt( "gripTorsoUntil", gameLocal.time + idMath::ClampInt( 0, recovery, remaining ) );
		}
	}
	target.spawnArgs.Delete( "gripEscapedByPush" );
	target.spawnArgs.Delete( "gripRank" );
	target.spawnArgs.Delete( "force_grip_velocity" );
	target.spawnArgs.Delete( "force_grip_owner" );
	target.spawnArgs.Delete( "force_grip_until" );
}

} // namespace jkx
