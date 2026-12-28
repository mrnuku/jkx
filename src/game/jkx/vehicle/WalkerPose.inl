// Copyright (C) 2026 JKX
#include "WalkerPose.h"

namespace jkx {
// CG_PlayerLegsYawFromMovement and CG_ATSTLegsYaw. The SP simulation
// supplies a complete command step here, not a fraction between snapshots.
static void WalkerLegsYawSP( idAnimator &animator, idDict &args, float oldYaw, float facing, const idVec3 &velocity,
							 bool backwards, int &clip ) {
	const float previous   = args.FindKey( "walkerLegYaw" ) ? args.GetFloat( "walkerLegYaw" ) : oldYaw;
	const bool	horizontal = velocity.x != 0 || velocity.y != 0;
	const float travel	   = horizontal ? idMath::AngleDelta( velocity.ToYaw( ), facing ) : 0;
	const float desired	   = facing + WalkerTravelYawSP( travel, backwards );
	float		target = previous + WalkerTargetStepSP( idMath::AngleDelta( desired, previous ), horizontal, travel );
	target			   = facing + idMath::ClampFloat( -60, 60, idMath::AngleDelta( target, facing ) );

	const idAnimBlend *legs	   = animator.CurrentAnim( ANIMCHANNEL_ALL );
	const int		   current = legs->AnimNum( );
	const int		   left	   = animator.GetAnim( "BOTH_TURN_LEFT1" );
	const int		   right   = animator.GetAnim( "BOTH_TURN_RIGHT1" );
	const bool		   turning = current && ( current == left || current == right );
	const bool		   moving  = horizontal || velocity.z != 0;
	// Raven compares the separately normalized headings for the standing
	// threshold, then takes the short arc for the actual turn.
	const float difference = idMath::AngleNormalize180( target ) - idMath::AngleNormalize180( previous );
	const int	idle	   = animator.GetAnim( "idle" );
	const int	turn =
		WalkerTurnClipSP( difference, moving, current == idle || current == animator.GetAnim( "BOTH_STAND1" ) );
	float yaw = previous;
	if ( turn && clip == idle && ( turn > 0 ? left : right ) ) {
		animator.PlayAnim( ANIMCHANNEL_ALL, turn > 0 ? left : right, gameLocal.time, 0 );
		clip = 0;
	} else if ( moving || turning || idMath::Fabs( difference ) > 45 ) {
		float progress = 0;
		if ( turning ) {
			const int duration = legs->GetEndTime( ) - legs->GetStartTime( );
			progress = duration > 0
						   ? idMath::ClampFloat( 0, 1, float( gameLocal.time - legs->GetStartTime( ) ) / duration )
						   : 1;
			if ( progress < 1 && clip == idle ) {
				clip = 0;
			}
		}
		yaw = idMath::AngleNormalize180( previous +
										 WalkerLegStepSP( idMath::AngleDelta( target, previous ), turning, progress ) );
	}
	args.SetFloat( "walkerLegYaw", yaw );
	// Keep the authoritative movement and gun axes pointed at the aim.
	// Model-space rotations turn the chassis and counter-rotate the turret.
	const jointHandle_t root  = animator.GetJointHandle( "Model_root" );
	const jointHandle_t chest = animator.GetJointHandle( "thoracic" );
	if ( root != INVALID_JOINT && chest != INVALID_JOINT ) {
		const idMat3 offset = idAngles( 0, idMath::AngleDelta( yaw, facing ), 0 ).ToMat3( );
		animator.SetJointAxis( root, JOINTMOD_WORLD, offset );
		animator.SetJointAxis( chest, JOINTMOD_WORLD, offset.Transpose( ) );
	}
}

idMat3 WalkerPoseJK3( idAnimator &animator, const idAngles &angles ) {
	// Academy MP uses the same thoracic post-rotation in server bolt
	// queries and client drawing. Keep yaw and bank on the legs alone.
	const jointHandle_t chest = animator.GetJointHandle( "thoracic" );
	if ( chest != INVALID_JOINT ) {
		animator.SetJointAxis( chest, JOINTMOD_LOCAL, idAngles( angles.pitch, 0, 0 ).ToMat3( ) );
	}
	return idAngles( 0, angles.yaw, angles.roll ).ToMat3( );
}

void WalkerGaitJK3( idAnimator &animator, float speed, float maximum, bool walking, bool occupied ) {
	const walkerGait_t stride = WalkerStrideJK3( speed, maximum, walking, occupied );
	const char		  *pose;
	switch ( stride ) {
		case walkerGait_t::OPEN:
			pose = "BOTH_STAND2";
			break;
		case walkerGait_t::STAND:
			pose = "BOTH_STAND1";
			break;
		case walkerGait_t::REVERSE:
			pose = "BOTH_WALKBACK1";
			break;
		case walkerGait_t::WALK:
			pose = "BOTH_WALK1";
			break;
		case walkerGait_t::RUN:
			pose = "BOTH_RUN1";
			break;
		default:
			return;
	}
	const int clip = animator.GetAnim( pose );
	if ( !clip || animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( ) == clip ) {
		return;
	}
	// These are whole-body MD5 clips. Running a second torso channel
	// would duplicate the foot-contact sounds authored on the legs.
	if ( stride == walkerGait_t::OPEN || stride == walkerGait_t::STAND ) {
		animator.PlayAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, WalkerBlendJK3( stride ) );
	} else {
		animator.CycleAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, WalkerBlendJK3( stride ) );
	}
}
} // namespace jkx
