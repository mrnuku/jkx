// Copyright (C) 2026 JKX
#include "Walker.h"
#include "../../jk3/vehicle/Movement.h"
#include "../../jk3/vehicle/WalkerPose.h"

namespace jkx {
idMat3 WalkerPoseJK3( idAnimator &animator, const idAngles &angles ) {
	// Academy MP uses the same thoracic post-rotation in server bolt
	// queries and client drawing. Keep yaw and bank on the legs alone.
	const jointHandle_t chest = animator.GetJointHandle( "thoracic" );
	if ( chest != INVALID_JOINT ) {
		animator.SetJointAxis( chest, JOINTMOD_LOCAL, idAngles( angles.pitch, 0, 0 ).ToMat3( ) );
	}
	return idAngles( 0, angles.yaw, angles.roll ).ToMat3( );
}
} // namespace jkx

void jkxMount::ProcessWalkerJK3MP( const rvVehiclePosition &seat ) {
	const float seconds		 = MS2SEC( gameLocal.GetMSec( ) );
	const float timeModifier = seconds * 60.0f;
	const float maximum		 = spawnArgs.GetFloat( "veh_speedMax" );
	const float turning		 = spawnArgs.GetFloat( "veh_turningSpeed" );
	const bool	walking		 = !( seat.mInputCmd.buttons & BUTTON_RUN );
	const bool	shocked		 = jkx::GroundShockJK3MP( gameLocal.time, spawnArgs.GetInt( "electrifyTime" ) );
	// Both server Update and predicted PMove orient before processing throttle.
	const float arc = seat.mInputAngles.yaw - viewAngles.yaw;
	viewAngles.yaw = idMath::AngleNormalize180( viewAngles.yaw +
												jkx::WalkerYawStepJK3MP( arc, speed, maximum, turning, timeModifier ) );
	viewAngles.pitch = seat.mInputAngles.pitch;
	viewAxis		 = jkx::WalkerPoseJK3( animator, viewAngles );
	speed			 = jkx::VehicleSpeedJK3(
		speed, seat.mInputCmd.forwardmove, spawnArgs.GetFloat( "veh_acceleration" ) * timeModifier,
		spawnArgs.GetFloat( "veh_decelIdle" ) * timeModifier, spawnArgs.GetFloat( "veh_speedIdle" ),
		spawnArgs.GetFloat( "veh_speedMin" ), jkx::WalkerLimitJK3MP( maximum, walking, shocked ) );
	if ( health <= 0 ) {
		speed = 0.0f;
	} else {
		jkx::WalkerGaitJK3( animator, speed, maximum, walking, HasDrivers( ) );
	}
	TraceGroundCommandJK3MP( *this, seat, speed, viewAngles.yaw );
	physicsObj.UseFlyMove( false );
	physicsObj.SetDelta( viewAxis[ 0 ] * speed * seconds );
}
