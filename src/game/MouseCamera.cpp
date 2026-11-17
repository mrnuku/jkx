#include "Game_local.h"
#include "MouseCamera.h"
#include "MouseDroid.h"


CLASS_DECLARATION( idCamera, idJKXMouseCamera )
END_CLASS

void idJKXMouseCamera::Save( idSaveGame *savefile ) const {
	mouse.Save( savefile );
	savefile->WriteAngles( returnAngles );
	savefile->WriteAngles( mouseAngles );
	savefile->WriteAngles( commandAngles );
}

void idJKXMouseCamera::Restore( idRestoreGame *savefile ) {
	mouse.Restore( savefile );
	savefile->ReadAngles( returnAngles );
	savefile->ReadAngles( mouseAngles );
	savefile->ReadAngles( commandAngles );
}

void idJKXMouseCamera::Initialize( idEntity *target, const idAngles &playerAngles, const usercmd_t &command ) {
	mouse		 = target;
	returnAngles = playerAngles;
	mouseAngles	 = idAngles( 0.0f, target->GetPhysics( )->GetAxis( )[ 0 ].ToYaw( ), 0.0f );
	commandAngles.Zero( );
	for ( int axis = 0; axis < 2; ++axis ) {
		commandAngles[ axis ] = SHORT2ANGLE( command.angles[ axis ] );
	}
}

void idJKXMouseCamera::UpdateCommand( const usercmd_t &command ) {
	for ( int axis = 0; axis < 2; ++axis ) {
		const float angle = SHORT2ANGLE( command.angles[ axis ] );
		mouseAngles[ axis ] += idMath::AngleNormalize180( angle - commandAngles[ axis ] );
		commandAngles[ axis ] = angle;
	}
	mouseAngles.pitch = idMath::ClampFloat( -75.0f, 75.0f, mouseAngles.pitch );
	mouseAngles.yaw	  = idMath::AngleNormalize180( mouseAngles.yaw );
	static_cast<idJKXMouseDroid *>( mouse.GetEntity( ) )
		->SetRemoteCommand( mouseAngles.yaw, float( command.forwardmove ) / 127.0f, float( command.rightmove ) / 127.0f,
							( command.buttons & BUTTON_RUN ) != 0 );
}

void idJKXMouseCamera::GetViewParms( renderView_t *view ) {
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( player == NULL ) {
		return;
	}
	gameLocal.CalcFov( player->DefaultFov( ), view->fov_x, view->fov_y );
	idEntity *target = mouse.GetEntity( );
	if ( target == NULL ) {
		player->GetViewPos( view->vieworg, view->viewaxis );
		return;
	}
	view->vieworg  = target->GetPhysics( )->GetOrigin( ) + idVec3( 0.0f, 0.0f, 8.0f );
	view->viewaxis = mouseAngles.ToMat3( );
	view->viewID   = target->entityNumber + 1;
	SetOrigin( view->vieworg );
}

void idJKXMouseCamera::Stop( ) {
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( player != NULL && player->GetPrivateCameraView( ) == this ) {
		player->ClearJKXRemoteMouse( );
	}
}
