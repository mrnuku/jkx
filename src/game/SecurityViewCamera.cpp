#include "Game_local.h"
#include "SecurityViewCamera.h"

CLASS_DECLARATION( idCamera, idJKXSecurityCamera )
EVENT( EV_Activate, idJKXSecurityCamera::Event_Use )
END_CLASS

idJKXSecurityCamera::~idJKXSecurityCamera( ) {
	if ( gameLocal.GameState( ) == GAMESTATE_ACTIVE ) {
		idPlayer *player = gameLocal.GetLocalPlayer( );
		if ( player != NULL && player->GetPrivateCameraView( ) == this ) {
			player->ClearJKXSecurityCamera( false );
		}
	}
}

void idJKXSecurityCamera::Spawn( ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	health		  = 10;
	fl.takedamage = ( spawnArgs.GetInt( "jkx_spawnflags" ) & 1 ) != 0;
	GetPhysics( )->SetClipBox( idBounds( idVec3( -8, -8, -12 ), idVec3( 8, 8, 0 ) ), 1 );
	GetPhysics( )->SetContents( CONTENTS_SOLID );
	renderEntity.suppressSurfaceInViewID = entityNumber + 1;
	if ( spawnArgs.GetString( "jkx_security_aim_entity" )[ 0 ] != '\0' ) {
		BecomeActive( TH_THINK );
	}
}

bool idJKXSecurityCamera::IsAvailable( ) const {
	return health > 0 && !IsHidden( ) && !spawnArgs.GetBool( "jkx_inactive" );
}

int idJKXSecurityCamera::UseDelay( ) const {
	return idMath::ClampInt( 0, 60000, spawnArgs.GetInt( "jkx_security_wait_ms", "500" ) );
}

idJKXSecurityCamera *idJKXSecurityCamera::NextCamera( ) const {
	const char *name = spawnArgs.GetString( "jkx_security_next_entity" );
	idEntity   *next = name[ 0 ] != '\0' ? gameLocal.FindEntity( name ) : NULL;
	if ( next == NULL || !next->IsType( idJKXSecurityCamera::Type ) ) {
		return NULL;
	}
	idJKXSecurityCamera *camera = static_cast<idJKXSecurityCamera *>( next );
	return camera->IsAvailable( ) ? camera : NULL;
}

void idJKXSecurityCamera::Think( ) {
	const char	   *name   = spawnArgs.GetString( "jkx_security_aim_entity" );
	const idEntity *target = name[ 0 ] != '\0' ? gameLocal.FindEntity( name ) : NULL;
	if ( target != NULL && health > 0 ) {
		const idVec3 direction = target->GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetOrigin( );
		if ( direction.LengthSqr( ) > 0.000001f ) {
			const idMat3 axis	= direction.ToAngles( ).ToMat3( );
			const bool	 moving = !axis.Compare( GetPhysics( )->GetAxis( ), 0.0001f );
			if ( moving ) {
				SetAxis( axis );
			}
			if ( moving != spawnArgs.GetBool( "jkx_security_moving" ) ) {
				spawnArgs.SetBool( "jkx_security_moving", moving );
				if ( moving ) {
					StartSound( "snd_security_move", SND_CHANNEL_BODY, 0, false, NULL );
				} else {
					StopSound( SND_CHANNEL_BODY, false );
				}
			}
		}
	}
	idEntity::Think( );
}

void idJKXSecurityCamera::GetViewParms( renderView_t *view ) {
	view->vieworg  = GetPhysics( )->GetOrigin( );
	view->viewaxis = GetPhysics( )->GetAxis( );
	view->viewID   = entityNumber + 1;
	gameLocal.CalcFov( 120.0f, view->fov_x, view->fov_y );
}

void idJKXSecurityCamera::NotifyView( idPlayer *player, bool enabled ) {
	const char *sound = spawnArgs.GetString( enabled ? "snd_security_on" : "snd_security_off" );
	if ( sound[ 0 ] != '\0' ) {
		const idSoundShader *shader = declManager->FindSound( sound, false );
		if ( shader != NULL ) {
			player->StartSoundShader( shader, SND_CHANNEL_ANY, 0, false, NULL );
		}
	}
	const char *target = spawnArgs.GetString( enabled ? "jkx_source_target3" : "jkx_source_target4" );
	if ( target[ 0 ] != '\0' ) {
		ActivateJKXNamedTargets( target, GetName( ), player );
	}
}

void idJKXSecurityCamera::Stop( ) {
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( player != NULL && player->GetPrivateCameraView( ) == this ) {
		player->ClearJKXSecurityCamera( );
	}
}

void idJKXSecurityCamera::Event_Use( idEntity *activator ) {
	if ( activator != NULL && activator == gameLocal.GetLocalPlayer( ) && IsAvailable( ) ) {
		static_cast<idPlayer *>( activator )->BeginJKXSecurityCamera( this );
	}
}

void idJKXSecurityCamera::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &direction,
								  int location ) {
	if ( !fl.takedamage ) {
		return;
	}
	fl.takedamage = false;
	GetPhysics( )->SetContents( 0 );
	StopSound( SND_CHANNEL_BODY, false );
	Hide( );
	Stop( );
	const char *target = spawnArgs.GetString( "jkx_security_close_target" );
	if ( target[ 0 ] != '\0' ) {
		ActivateJKXNamedTargets( target, GetName( ), attacker );
	}
}
