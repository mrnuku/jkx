#include "../../Game_local.h"
#include "MouseCamera.h"
#include "../ai/MouseDroid.h"
#include "../ai/GroundDroid.h"


CLASS_DECLARATION( idCamera, jkxMouseCamera )
END_CLASS

void jkxMouseCamera::Save( idSaveGame *savefile ) const {
	mouse.Save( savefile );
	savefile->WriteAngles( returnAngles );
	savefile->WriteAngles( mouseAngles );
	savefile->WriteAngles( commandAngles );
}

void jkxMouseCamera::Restore( idRestoreGame *savefile ) {
	mouse.Restore( savefile );
	savefile->ReadAngles( returnAngles );
	savefile->ReadAngles( mouseAngles );
	savefile->ReadAngles( commandAngles );
}

idEntity *jkxMouseCamera::FindTarget( const char *name ) {
	if ( !name[ 0 ] ) {
		return NULL;
	}
	for ( idEntity *target = gameLocal.spawnedEntities.Next( ); target; target = target->spawnNode.Next( ) ) {
		const bool mouseDroid = target->IsType( jkxMouseDroid::Type );
		if ( target->health <= 0 || target->IsHidden( ) ||
			 ( !mouseDroid && !target->IsType( jkxGroundDroid::Type ) ) ) {
			continue;
		}
		if ( !idStr::Icmp( target->spawnArgs.GetString( "source_targetname" ), name ) ||
			 ( mouseDroid && !idStr::Icmp( target->spawnArgs.GetString( "source_script_targetname" ), name ) ) ) {
			return target;
		}
	}
	return NULL;
}

void jkxMouseCamera::ReleaseTarget( ) {
	idEntity *target = mouse.GetEntity( );
	if ( target && target->IsType( jkxGroundDroid::Type ) ) {
		static_cast<jkxGroundDroid *>( target )->ClearRemoteCommand( );
	} else if ( target ) {
		static_cast<jkxMouseDroid *>( target )->ClearRemoteCommand( );
	}
}

void jkxMouseCamera::Initialize( idEntity *target, const idAngles &playerAngles, const usercmd_t &command ) {
	mouse		 = target;
	returnAngles = playerAngles;
	mouseAngles	 = idAngles( 0.0f, target->GetPhysics( )->GetAxis( )[ 0 ].ToYaw( ), 0.0f );
	if ( target->IsType( jkxGroundDroid::Type ) ) {
		idVec3 eye;
		idMat3 axis;
		static_cast<jkxGroundDroid *>( target )->GetViewPos( eye, axis );
		mouseAngles = axis.ToAngles( );
	}
	commandAngles.Zero( );
	for ( int axis = 0; axis < 2; ++axis ) {
		commandAngles[ axis ] = SHORT2ANGLE( command.angles[ axis ] );
	}
}

void jkxMouseCamera::UpdateCommand( const usercmd_t &command ) {
	for ( int axis = 0; axis < 2; ++axis ) {
		const float angle = SHORT2ANGLE( command.angles[ axis ] );
		mouseAngles[ axis ] += idMath::AngleNormalize180( angle - commandAngles[ axis ] );
		commandAngles[ axis ] = angle;
	}
	mouseAngles.pitch = idMath::ClampFloat( -75.0f, 75.0f, mouseAngles.pitch );
	mouseAngles.yaw	  = idMath::AngleNormalize180( mouseAngles.yaw );
	idEntity *target  = mouse.GetEntity( );
	if ( target->IsType( jkxGroundDroid::Type ) ) {
		static_cast<jkxGroundDroid *>( target )->SetRemoteCommand(
			mouseAngles.yaw, float( command.forwardmove ) / 127.0f, ( command.buttons & BUTTON_RUN ) != 0 );
		return;
	}
	static_cast<jkxMouseDroid *>( mouse.GetEntity( ) )
		->SetRemoteCommand( mouseAngles.yaw, float( command.forwardmove ) / 127.0f, float( command.rightmove ) / 127.0f,
							( command.buttons & BUTTON_RUN ) != 0 );
}

void jkxMouseCamera::GetViewParms( renderView_t *view ) {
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
	view->vieworg  = target->IsType( jkxGroundDroid::Type )
						 ? static_cast<jkxGroundDroid *>( target )->GetEyePosition( )
						 : target->GetPhysics( )->GetOrigin( ) + idVec3( 0.0f, 0.0f, 8.0f );
	view->viewaxis = mouseAngles.ToMat3( );
	view->viewID   = target->entityNumber + 1;
	SetOrigin( view->vieworg );
}

void jkxMouseCamera::Stop( ) {
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( player != NULL && player->GetPrivateCameraView( ) == this ) {
		player->ClearRemoteMouse( );
	}
}
