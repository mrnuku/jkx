// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "MouseCamera.h"
#include "../../sp/camera/TimeView.h"
#include "../../ai/MouseDroid.h"
#include "../../ai/GroundDroid.h"
#include "../../ai/Jedi.h"
#include "../../sp/force/Jump.h"


CLASS_DECLARATION( idCamera, jkxMouseCamera )
END_CLASS

void jkxMouseCamera::Save( idSaveGame *savefile ) const {
	viewEntity.Save( savefile );
	savefile->WriteAngles( returnAngles );
	savefile->WriteAngles( mouseAngles );
	savefile->WriteAngles( commandAngles );
}

void jkxMouseCamera::Restore( idRestoreGame *savefile ) {
	viewEntity.Restore( savefile );
	savefile->ReadAngles( returnAngles );
	savefile->ReadAngles( mouseAngles );
	savefile->ReadAngles( commandAngles );
}

idEntity *jkxMouseCamera::FindTarget( const char *name ) {
	if ( !name[ 0 ] ) {
		return NULL;
	}
	// G_Find checks targetname in slot order. Preserve the native mouse
	// spawner alias only as a fallback after all authored names.
	idEntity *alias = NULL;
	for ( int i = 1; i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *target = gameLocal.entities[ i ];
		if ( !target ) {
			continue;
		}
		if ( !idStr::Icmp( target->spawnArgs.GetString( "source_targetname" ), name ) ) {
			return target;
		}
		if ( !alias && target->IsType( jkxMouseDroid::Type ) &&
			 !idStr::Icmp( target->spawnArgs.GetString( "source_script_targetname" ), name ) ) {
			alias = target;
		}
	}
	return alias;
}

bool jkxMouseCamera::JumpToExit( ) const {
	idEntity *target = viewEntity.GetEntity( );
	if ( !target || !target->IsType( jkxNPC::Type ) || static_cast<jkxNPC *>( target )->FlyingCreature( ) ) {
		return false;
	}
	if ( target->IsType( jkxGroundDroid::Type ) ) {
		return true;
	}
	return jkx::CantJumpSP( target->spawnArgs.GetString( "npc_class", target->GetEntityDefName( ) ) );
}

void jkxMouseCamera::ReleaseTarget( ) {
	idEntity *target = viewEntity.GetEntity( );
	if ( target && !spawnArgs.FindKey( "controlledTime" ) && target->IsType( jkxGroundDroid::Type ) ) {
		static_cast<jkxGroundDroid *>( target )->ClearRemoteCommand( );
	} else if ( target && target->IsType( jkxNPC::Type ) ) {
		static_cast<jkxNPC *>( target )->EndControl( );
	}
}

void jkxMouseCamera::Initialize( idEntity *target, const idAngles &playerAngles, const usercmd_t &command ) {
	viewEntity	 = target;
	returnAngles = playerAngles;
	mouseAngles	 = idAngles( 0.0f, target->GetPhysics( )->GetAxis( )[ 0 ].ToYaw( ), 0.0f );
	if ( target->IsType( jkxNPC::Type ) ) {
		idVec3 eye;
		idMat3 axis;
		static_cast<jkxNPC *>( target )->GetViewPos( eye, axis );
		mouseAngles = axis.ToAngles( );
	}
	if ( target->IsType( jkxNPC::Type ) &&
		 ( spawnArgs.FindKey( "controlledTime" ) || !target->IsType( jkxGroundDroid::Type ) ) ) {
		static_cast<jkxNPC *>( target )->BeginControl( );
	}
	commandAngles.Zero( );
	for ( int axis = 0; axis < 2; ++axis ) {
		commandAngles[ axis ] = SHORT2ANGLE( command.angles[ axis ] );
	}
}

void jkxMouseCamera::UpdateCommand( const usercmd_t &command ) {
	idEntity *target = viewEntity.GetEntity( );
	if ( !target || !target->IsType( jkxNPC::Type ) ) {
		return;
	}
	const bool locked =
		target->IsType( jkxJedi::Type ) && static_cast<jkxJedi *>( target )->UpdateControlledTaunt( command );
	for ( int axis = 0; axis < 2; ++axis ) {
		const float angle = SHORT2ANGLE( command.angles[ axis ] );
		if ( !locked ) {
			mouseAngles[ axis ] += idMath::AngleNormalize180( angle - commandAngles[ axis ] );
		}
		commandAngles[ axis ] = angle;
	}
	if ( locked ) {
		return;
	}
	mouseAngles.pitch = idMath::ClampFloat( -75.0f, 75.0f, mouseAngles.pitch );
	mouseAngles.yaw	  = idMath::AngleNormalize180( mouseAngles.yaw );
	if ( spawnArgs.FindKey( "controlledTime" ) || !target->IsType( jkxGroundDroid::Type ) ) {
		static_cast<jkxNPC *>( target )->ControlCommand( mouseAngles, command,
														 spawnArgs.GetInt( "controlledTime" ) > gameLocal.time );
		return;
	}
	static_cast<jkxGroundDroid *>( target )->SetRemoteCommand( mouseAngles.yaw, float( command.forwardmove ) / 127.0f,
															   ( command.buttons & BUTTON_RUN ) != 0 );
}

void jkxMouseCamera::GetViewParms( renderView_t *view ) {
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( player == NULL ) {
		return;
	}
	gameLocal.CalcFov( player->DefaultFov( ), view->fov_x, view->fov_y );
	idEntity *target = viewEntity.GetEntity( );
	if ( target == NULL ) {
		player->GetViewPos( view->vieworg, view->viewaxis );
		return;
	}
	if ( target->IsType( jkxNPC::Type ) ) {
		if ( !gameLocal.isMultiplayer && !pm_thirdPerson.GetBool( ) ) {
			const idDict &args = target->spawnArgs;
			const float	  horizontal =
				args.FindKey( "hfov" ) ? args.GetFloat( "hfov" ) : args.GetFloat( "fov", "180" ) * 0.5f;
			gameLocal.CalcFov( jkx::RemoteEyeFovSP( horizontal ), view->fov_x, view->fov_y );
		}
		view->vieworg  = static_cast<jkxNPC *>( target )->GetEyePosition( );
		view->viewaxis = mouseAngles.ToMat3( );
	} else {
		// Non-client views follow the entity's pose, without a player eye offset.
		view->vieworg  = target->GetPhysics( )->GetOrigin( );
		view->viewaxis = target->GetPhysics( )->GetAxis( );
	}
	view->viewID = target->entityNumber + 1;
	SetOrigin( view->vieworg );
}

void jkxMouseCamera::Stop( ) {
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( player != NULL && player->GetPrivateCameraView( ) == this ) {
		player->ClearRemoteMouse( );
	}
}
