// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "SecurityViewCamera.h"
#include "SecurityPolicy.h"

static const idEventDef EV_SecuritySparks( "<securitySparks>" );
static const int		CAMERA_FRAME = 100;

CLASS_DECLARATION( idCamera, jkxSecurityViewCamera )
EVENT( EV_Activate, jkxSecurityViewCamera::Event_Use )
EVENT( EV_SecuritySparks, jkxSecurityViewCamera::Event_Sparks )
END_CLASS

jkxSecurityViewCamera::~jkxSecurityViewCamera( ) {
	if ( gameLocal.GameState( ) == GAMESTATE_ACTIVE ) {
		idPlayer *player = gameLocal.GetLocalPlayer( );
		if ( player != NULL && player->GetPrivateCameraView( ) == this ) {
			player->ClearSecurityCamera( false );
		}
	}
}

void jkxSecurityViewCamera::Spawn( ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || GetGameTitle( ) == jkx::TITLE_UNSET ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	health		  = 10;
	fl.takedamage = ( spawnArgs.GetInt( "spawnflags" ) & 1 ) != 0;
	// Only the visual model turns. The vulnerable box stays world-aligned.
	spawnArgs.SetAngles( "security_base", GetPhysics( )->GetAxis( ).ToAngles( ) );
	SetAxis( mat3_identity );
	GetPhysics( )->SetClipBox( idBounds( idVec3( -8, -8, -12 ), idVec3( 8, 8, 0 ) ), 1 );
	GetPhysics( )->SetContents( CONTENTS_SOLID );
	renderEntity.suppressSurfaceInViewID = entityNumber + 1;
	spawnArgs.SetInt( "security_next_aim", gameLocal.time + CAMERA_FRAME );
	BecomeActive( TH_THINK );
}

bool jkxSecurityViewCamera::IsAvailable( ) const {
	// Raven's camera_use deliberately permits a broken camera in the chain.
	return !IsUseInactive( ) && !firingTarget;
}

int jkxSecurityViewCamera::UseDelay( ) const {
	return spawnArgs.GetInt( "security_wait_ms", "500" );
}

idEntity *jkxSecurityViewCamera::FindTarget( const char *key, const char *entityKey ) const {
	const char *target = spawnArgs.GetString( key );
	if ( *target ) {
		// G_Find walks entity slots again at every sample, including moving trains.
		for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
			idEntity *other = gameLocal.entities[ i ];
			if ( other && other->GetInstance( ) == GetInstance( ) &&
				 !idStr::Icmp( target, other->spawnArgs.GetString( "source_targetname" ) ) ) {
				return other;
			}
		}
	}
	const char *name = spawnArgs.GetString( entityKey );
	return *name ? gameLocal.FindEntity( name ) : NULL;
}

void jkxSecurityViewCamera::Aim( ) {
	idVec3			point;
	const idEntity *target = FindTarget( "source_target", "security_aim_entity" );
	if ( target ) {
		point = target->GetPhysics( )->GetOrigin( );
	} else if ( !spawnArgs.GetVector( "aim_origin", "0 0 0", point ) ) {
		return;
	}
	idAngles angles = ( point - GetPhysics( )->GetOrigin( ) ).ToAngles( );
	angles.Normalize180( );
	const idAngles current = spawnArgs.GetAngles( "security_current" );
	const idAngles base	   = spawnArgs.FindKey( "security_current" ) ? current : spawnArgs.GetAngles( "security_base" );
	// Raven wraps the scaled angular velocity, not the displacement.
	idAngles delta = ( angles - base ) * 10.0f;
	delta.Normalize180( );
	spawnArgs.SetAngles( "security_base", base );
	spawnArgs.SetInt( "security_tr_time", gameLocal.time );
	spawnArgs.SetAngles( "security_delta", delta );
	spawnArgs.SetAngles( "security_current", angles );
	const idAngles change = angles - current;
	const bool	   moving = change.pitch * change.pitch + change.yaw * change.yaw + change.roll * change.roll > 0.01f;
	if ( moving != spawnArgs.GetBool( "security_moving" ) ) {
		spawnArgs.SetBool( "security_moving", moving );
		if ( moving ) {
			StartSound( "snd_security_move", SND_CHANNEL_BODY, SSF_LOOPING, false, NULL );
		} else {
			StopSound( SND_CHANNEL_BODY, false );
		}
	}
}

bool jkxSecurityViewCamera::GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) {
	if ( !spawnArgs.FindKey( "security_base" ) ) {
		return false;
	}
	origin.Zero( );
	const int elapsed = idMath::ClampInt( 0, CAMERA_FRAME, gameLocal.time - spawnArgs.GetInt( "security_tr_time" ) );
	axis = ( spawnArgs.GetAngles( "security_base" ) + spawnArgs.GetAngles( "security_delta" ) * MS2SEC( elapsed ) )
			   .ToMat3( );
	return true;
}

void jkxSecurityViewCamera::UpdateCommand( const usercmd_t &cmd ) {
	// Retain the latest unmasked command for camera_aim's 100 ms poll.
	const int action =
		jkx::SecurityCommand( GetGameTitle( ) == jkx::GAME_JK2, cmd.forwardmove || cmd.rightmove, cmd.upmove,
							  ( cmd.flags & UCF_SABER_BLOCK ) != 0, ( cmd.buttons & BUTTON_USE ) != 0 );
	if ( spawnArgs.GetInt( "security_action" ) != action ) {
		spawnArgs.SetInt( "security_action", action );
	}
}

void jkxSecurityViewCamera::Think( ) {
	if ( gameLocal.time >= spawnArgs.GetInt( "security_next_aim" ) ) {
		spawnArgs.SetInt( "security_next_aim", gameLocal.time + CAMERA_FRAME );
		idPlayer *player = gameLocal.GetLocalPlayer( );
		if ( player && player->GetPrivateCameraView( ) == this ) {
			idEntityPtr<idEntity> self( this );
			const int			  action = spawnArgs.GetInt( "security_action" );
			if ( action == jkx::SECURITY_LEAVE || action == jkx::SECURITY_JUMP ) {
				player->ClearSecurityCamera( );
				if ( action == jkx::SECURITY_JUMP ) {
					// Academy and OpenJK Outcast absorb the jump used to leave the feed.
					player->spawnArgs.SetInt( "aimDebounceTime", gameLocal.time + 500 );
					player->spawnArgs.SetInt( "security_exit_until", gameLocal.time + 500 );
				}
			} else if ( jkx::SecurityCycleReady( action, gameLocal.time,
												 player->spawnArgs.GetInt( "security_next_use" ) ) ) {
				Event_Use( player );
			}
			if ( !self.GetEntity( ) ) {
				return;
			}
		}
		Aim( );
	}
	if ( spawnArgs.FindKey( "security_current" ) ) {
		UpdateVisuals( );
	}
	idEntity::Think( );
}

void jkxSecurityViewCamera::GetViewParms( renderView_t *view ) {
	view->vieworg  = GetPhysics( )->GetOrigin( );
	view->viewaxis = renderEntity.axis;
	view->viewID   = entityNumber + 1;
	gameLocal.CalcFov( 120.0f, view->fov_x, view->fov_y );
}

void jkxSecurityViewCamera::NotifyView( idPlayer *player, bool enabled ) {
	const char *sound = spawnArgs.GetString( enabled ? "snd_security_on" : "snd_security_off" );
	if ( sound[ 0 ] != '\0' ) {
		const idSoundShader *shader = declManager->FindSound( sound, false );
		if ( shader != NULL ) {
			player->StartSoundShader( shader, SND_CHANNEL_ANY, 0, false, NULL );
		}
	}
}

bool jkxSecurityViewCamera::FireViewTarget( idPlayer *player, bool enabled ) {
	if ( firingTarget ) {
		return false;
	}
	idEntityPtr<idEntity> self( this );
	firingTarget	   = true;
	const char *target = spawnArgs.GetString( enabled ? "source_target3" : "source_target4" );
	if ( target[ 0 ] != '\0' ) {
		ActivateNamedTargets( target, GetName( ), player );
	}
	if ( !self.GetEntity( ) ) {
		return false;
	}
	firingTarget = false;
	return true;
}

void jkxSecurityViewCamera::Stop( ) {
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( player != NULL && player->GetPrivateCameraView( ) == this ) {
		player->ClearSecurityCamera( );
	}
}

void jkxSecurityViewCamera::Event_Use( idEntity *activator ) {
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( !player || player != activator || !IsAvailable( ) ) {
		return;
	}
	if ( player->GetPrivateCameraView( ) != this ) {
		player->BeginSecurityCamera( this );
		return;
	}
	player->spawnArgs.SetInt( "security_next_use", gameLocal.time + UseDelay( ) );
	idEntity *next = FindTarget( "source_target2", "security_next_entity" );
	if ( !next ) {
		player->ClearSecurityCamera( );
	} else if ( next != this && next->IsType( jkxSecurityViewCamera::Type ) ) {
		player->BeginSecurityCamera( static_cast<jkxSecurityViewCamera *>( next ) );
	}
}

void jkxSecurityViewCamera::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &direction,
									int location ) {
	if ( !fl.takedamage ) {
		return;
	}
	fl.takedamage = false;
	idEntityPtr<idEntity> self( this );
	Stop( );
	if ( !self.GetEntity( ) ) {
		return;
	}
	const char *target = spawnArgs.GetString( "security_close_target" );
	if ( *target ) {
		ActivateNamedTargets( target, GetName( ), gameLocal.GetLocalPlayer( ) );
		if ( !self.GetEntity( ) ) {
			return;
		}
	}
	GetPhysics( )->SetContents( 0 );
	Hide( );
	if ( *spawnArgs.GetString( "fx_security_sparks" ) ) {
		// SP_fx_runner links after 400 ms and fires 200 ms after linking.
		PostEventMS( &EV_SecuritySparks, 600 );
	}
}

void jkxSecurityViewCamera::Event_Sparks( ) {
	// SP_fx_runner reads its defaults over camera_die's proposed delay and angle.
	gameLocal.PlayEffect( spawnArgs, "fx_security_sparks", GetPhysics( )->GetOrigin( ), idAngles( -90, 0, 0 ).ToMat3( ),
						  false );
	PostEventMS( &EV_SecuritySparks, 200 );
}
