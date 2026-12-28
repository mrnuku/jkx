// Copyright (C) 2026 JKX
#include "SecurityPolicy.h"

static void ClearRemoteOpticsSP( idPlayer &player ) {
	// G_SetViewEntity drops zoom even on a repeated request for the same view.
	player.ProcessEvent( &EV_Player_ZoomOut );
	player.spawnArgs.SetBool( "binoculars_active", false );
	player.spawnArgs.SetBool( "goggles_active", false );
	player.spawnArgs.SetBool( "disruptor_zoom", false );
}

bool idPlayer::BeginPanelTurret( jkxPanelTurret *camera ) {
	if ( !camera || !IsJK2ForceWorld( ) || health <= 0 || spectating || noclip || gameLocal.inCinematic ||
		 gameLocal.GetCamera( ) || IsInVehicle( ) ) {
		return false;
	}
	ClearRemoteOpticsSP( *this );
	if ( privateCameraView == camera ) {
		return true;
	}
	if ( privateCameraView ) {
		ClearRemoteMouse( );
		ClearSecurityCamera( false );
		ClearPanelTurret( );
		if ( privateCameraView ) {
			return false;
		}
	}
	spawnArgs.SetAngles( "panel_return_angles", viewAngles );
	// Like G_SetViewEntity, transfer the view without hiding the player body.
	privateCameraView = camera;
	jkx::ExitViewPromptSP( );
	StopFiring( );
	physicsObj.SetLinearVelocity( vec3_origin );
	return true;
}

void idPlayer::ClearPanelTurret( ) {
	if ( privateCameraView && privateCameraView->IsType( jkxPanelTurret::Type ) ) {
		privateCameraView = NULL;
		SetViewAngles( spawnArgs.GetAngles( "panel_return_angles" ) );
	}
}

bool idPlayer::BeginSecurityCamera( jkxSecurityViewCamera *camera ) {
	if ( camera == NULL || !camera->IsAvailable( ) || !IsJK2ForceWorld( ) || health <= 0 || spectating || noclip ||
		 gameLocal.inCinematic || gameLocal.GetCamera( ) != NULL || IsInVehicle( ) ||
		 ( privateCameraView != NULL && !privateCameraView->IsType( jkxSecurityViewCamera::Type ) ) ) {
		return false;
	}
	ClearRemoteOpticsSP( *this );
	if ( camera == privateCameraView ) {
		return true;
	}
	if ( !camera->FireViewTarget( this, true ) ) {
		return false;
	}
	if ( privateCameraView == NULL ) {
		spawnArgs.SetVector( "security_return_angles", idVec3( viewAngles.pitch, viewAngles.yaw, viewAngles.roll ) );
	}
	camera->spawnArgs.SetInt( "security_action", 0 );
	spawnArgs.SetInt( "security_next_use", gameLocal.time + camera->UseDelay( ) );
	// Avoid SetPrivateCameraView: its generic path hides the player body.
	privateCameraView = camera;
	jkx::ExitViewPromptSP( );
	StopFiring( );
	physicsObj.SetLinearVelocity( vec3_origin );
	camera->NotifyView( this, true );
	return true;
}

void idPlayer::ClearSecurityCamera( bool notify ) {
	if ( privateCameraView == NULL || !privateCameraView->IsType( jkxSecurityViewCamera::Type ) ) {
		return;
	}
	jkxSecurityViewCamera *camera = static_cast<jkxSecurityViewCamera *>( privateCameraView );
	if ( notify && !camera->FireViewTarget( this, false ) ) {
		return;
	}
	privateCameraView	 = NULL;
	const idVec3 restore = spawnArgs.GetVector( "security_return_angles" );
	SetViewAngles( idAngles( restore.x, restore.y, restore.z ) );
	if ( notify ) {
		camera->NotifyView( this, false );
	}
}

void idPlayer::ApplySecurityCameraInput( ) {
	if ( privateCameraView && privateCameraView->IsType( jkxPanelTurret::Type ) ) {
		if ( health <= 0 || spectating || noclip || gameLocal.inCinematic || gameLocal.GetCamera( ) ) {
			ClearPanelTurret( );
		} else {
			static_cast<jkxPanelTurret *>( privateCameraView )->UpdateCommand( *this, usercmd );
		}
	} else if ( privateCameraView != NULL ) {
		if ( !privateCameraView->IsType( jkxSecurityViewCamera::Type ) ) {
			return;
		}
		jkxSecurityViewCamera *camera = static_cast<jkxSecurityViewCamera *>( privateCameraView );
		if ( !camera->IsAvailable( ) || health <= 0 || spectating || noclip || gameLocal.inCinematic ||
			 gameLocal.GetCamera( ) != NULL ) {
			ClearSecurityCamera( );
		} else {
			camera->UpdateCommand( usercmd );
		}
	} else if ( gameLocal.time >= spawnArgs.GetInt( "security_exit_until" ) ) {
		return;
	}
	usercmd.forwardmove = 0;
	usercmd.rightmove	= 0;
	usercmd.upmove		= 0;
	usercmd.buttons &= BUTTON_MLOOK;
	oldFlags = usercmd.flags;
}

void idPlayer::ClearRemoteMouse( ) {
	if ( privateCameraView == NULL || !privateCameraView->IsType( jkxMouseCamera::Type ) ) {
		return;
	}
	jkxMouseCamera *camera = static_cast<jkxMouseCamera *>( privateCameraView );
	if ( camera->spawnArgs.FindKey( "controlledTime" ) && !idStr::Cmp( ai_debugActions.GetString( ), "*" ) ) {
		gameLocal.Printf( "CONTROL_RELEASE t=%d deadline=%d\n", gameLocal.time,
						  camera->spawnArgs.GetInt( "controlledTime" ) );
	}
	camera->ReleaseTarget( );
	privateCameraView = NULL;
	SetViewAngles( camera->GetReturnAngles( ) );
	camera->PostEventMS( &EV_Remove, 0 );
}

void idPlayer::ApplyRemoteMouseInput( ) {
	if ( privateCameraView != NULL && privateCameraView->IsType( jkxMouseCamera::Type ) ) {
		jkxMouseCamera *camera	 = static_cast<jkxMouseCamera *>( privateCameraView );
		idEntity	   *mouse	 = camera->GetViewEntity( );
		const int		deadline = camera->spawnArgs.GetInt( "controlledTime" );
		const bool		recast =
			deadline &&
			( ( ( usercmd.flags ^ oldFlags ) & UCF_IMPULSE_SEQUENCE && usercmd.impulse == JK2_MIND_TRICK_IMPULSE ) ||
			  ( ( usercmd.buttons & BUTTON_FORCE ) && !camera->spawnArgs.GetBool( "controlForceHeld" ) &&
				!idStr::Icmp( jkx::SelectedForcePower( *this ), "mindtrick" ) ) );
		camera->spawnArgs.SetBool( "controlForceHeld", ( usercmd.buttons & BUTTON_FORCE ) != 0 );
		const int action = deadline
							   ? jkx::SECURITY_IDLE
							   : jkx::RemoteViewExitSP( GetGameTitle( ) == jkx::GAME_JK2, camera->JumpToExit( ),
														usercmd.upmove > 0, ( usercmd.flags & UCF_SABER_BLOCK ) != 0 );
		if ( jkx::ReleaseRemoteSP( gameLocal.time, deadline, recast, action == jkx::SECURITY_JUMP ) ||
			 action == jkx::SECURITY_LEAVE || ( deadline && spawnArgs.GetInt( "force_mindtrick_level" ) < 4 ) ||
			 mouse == NULL || ( mouse->IsType( idActor::Type ) && mouse->health <= 0 ) || health <= 0 || spectating ||
			 gameLocal.GetCamera( ) != NULL ) {
			ClearRemoteMouse( );
			if ( action == jkx::SECURITY_JUMP ) {
				spawnArgs.SetInt( "aimDebounceTime", gameLocal.time + 500 );
				spawnArgs.SetInt( "remote_mouse_exit_until", gameLocal.time + 500 );
			}
		} else {
			camera->UpdateCommand( usercmd );
		}
	} else if ( gameLocal.time >= spawnArgs.GetInt( "remote_mouse_exit_until" ) ) {
		return;
	}
	usercmd.forwardmove = 0;
	usercmd.rightmove	= 0;
	usercmd.upmove		= 0;
	usercmd.buttons &= BUTTON_MLOOK;
	oldFlags = usercmd.flags;
}

void idPlayer::Event_SetViewEntity( const char *target ) {
	if ( !IsJK2ForceWorld( ) ) {
		idThread::ReturnInt( 0 );
		return;
	}
	if ( idStr::Icmp( target, "NULL" ) == 0 || idStr::Icmp( target, "none" ) == 0 ) {
		ClearRemoteMouse( );
		ClearSecurityCamera( false );
		ClearPanelTurret( );
		idThread::ReturnInt( 1 );
		return;
	}
	idEntity	   *mouse		  = jkxMouseCamera::FindTarget( target );
	jkxMouseCamera *currentCamera = NULL;
	if ( privateCameraView != NULL && privateCameraView->IsType( jkxMouseCamera::Type ) ) {
		currentCamera = static_cast<jkxMouseCamera *>( privateCameraView );
	}
	if ( !mouse || mouse == this || health <= 0 || spectating || gameLocal.GetCamera( ) ||
		 ( privateCameraView && !currentCamera && !privateCameraView->IsType( jkxSecurityViewCamera::Type ) &&
		   !privateCameraView->IsType( jkxPanelTurret::Type ) ) ) {
		gameLocal.Warning( "JKX_VIEW_ENTITY_UNAVAILABLE on '%s' (target '%s')", GetName( ), target );
		// A missing view target leaves the prior view and script sequence running.
		idThread::ReturnInt( 1 );
		return;
	}
	ClearRemoteOpticsSP( *this );
	if ( mouse == privateCameraView || ( currentCamera && mouse == currentCamera->GetViewEntity( ) ) ) {
		idThread::ReturnInt( 1 );
		return;
	}
	ClearRemoteMouse( );
	ClearSecurityCamera( false );
	ClearPanelTurret( );
	if ( mouse->IsType( jkxSecurityViewCamera::Type ) ) {
		// Q3_SetViewEntity does not invoke camera_use's target3 or entry sound.
		// Keep the real camera as the viewer so camera_die sees the match.
		spawnArgs.SetAngles( "security_return_angles", viewAngles );
		mouse->spawnArgs.SetInt( "security_action", 0 );
		spawnArgs.SetInt( "security_next_use", 0 );
		privateCameraView = static_cast<jkxSecurityViewCamera *>( mouse );
		jkx::ExitViewPromptSP( );
		StopFiring( );
		physicsObj.SetLinearVelocity( vec3_origin );
		idThread::ReturnInt( 1 );
		return;
	}
	idThread::ReturnInt( BeginRemoteView( mouse, 0 ) );
}

bool idPlayer::BeginRemoteView( idEntity *mouse, int duration ) {
	idDict args;
	if ( duration ) {
		args.SetInt( "controlledTime", gameLocal.time + duration );
		args.SetBool( "controlForceHeld", ( usercmd.buttons & BUTTON_FORCE ) != 0 );
	}
	args.SetBool( "noclipmodel", true );
	args.SetBool( "cinematic", true );
	args.SetVector( "origin", mouse->GetPhysics( )->GetOrigin( ) );
	idEntity *camera = gameLocal.SpawnEntityType( *jkxMouseCamera::Type, &args );
	if ( camera == NULL ) {
		gameLocal.Warning( "JKX_VIEW_ENTITY_CAMERA_FAILED on '%s'", GetName( ) );
		return false;
	}
	jkxMouseCamera *remoteCamera = static_cast<jkxMouseCamera *>( camera );
	if ( duration ) {
		ClearRemoteOpticsSP( *this );
	}
	remoteCamera->Initialize( mouse, viewAngles, usercmd );
	// Keep Kyle visible, solid, and vulnerable at the console.
	privateCameraView = remoteCamera;
	// Timed possession uses recast and flyers reserve jump for steering.
	if ( !duration && remoteCamera->JumpToExit( ) ) {
		jkx::ExitViewPromptSP( );
	}
	StopFiring( );
	physicsObj.SetLinearVelocity( vec3_origin );
	return true;
}
