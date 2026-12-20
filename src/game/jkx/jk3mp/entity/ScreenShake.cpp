#include "../../../Game_local.h"
#include "ScreenShake.h"
#include "ShakePolicy.h"

CLASS_DECLARATION( idTarget, jkxScreenShake )
EVENT( EV_Activate, jkxScreenShake::Event_Activate )
END_CLASS

void jkxScreenShake::Event_Activate( idEntity *activator ) {
	const bool global = spawnArgs.GetInt( "globalshake", "1" ) != 0;
	const int  area	  = global ? -1 : gameLocal.pvs.GetPVSArea( GetPhysics( )->GetOrigin( ) );
	if ( !jkx::SendShake( gameLocal.GameVariant( ), gameLocal.isClient, global, area ) || IsUseInactive( ) ||
		 spawnArgs.GetBool( "use_disabled" ) ) {
		return;
	}

	// Use_Target_Screenshake passes no single-client target. In particular,
	// the activator does not restrict who receives the temporary event.
	const float intensity = spawnArgs.GetFloat( "intensity", "10" );
	const int	duration  = spawnArgs.GetInt( "duration", "800" );
	idBitMsg	msg;
	byte		buffer[ 16 ];
	msg.Init( buffer, sizeof( buffer ) );
	msg.WriteByte( GAME_UNRELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( this ), 32 );
	msg.WriteByte( EVENT_SCREENSHAKE );
	msg.WriteFloat( intensity );
	msg.WriteLong( duration );
	gameLocal.SendUnreliableMessagePVS( msg, this, area );

	// The native message path excludes the listen server's local view.
	idPlayer *local = gameLocal.GetLocalPlayer( );
	if ( !local || local->GetInstance( ) != GetInstance( ) ) {
		return;
	}
	if ( !global ) {
		const pvsHandle_t pvs	  = gameLocal.GetClientPVS( local, PVS_NORMAL );
		const bool		  visible = gameLocal.pvs.InCurrentPVS( pvs, area );
		gameLocal.pvs.FreeCurrentPVS( pvs );
		if ( !visible ) {
			return;
		}
	}
	StartShake( intensity, duration );
}

bool jkxScreenShake::ClientReceiveEvent( int event, int time, const idBitMsg &msg ) {
	if ( event != EVENT_SCREENSHAKE ) {
		return idTarget::ClientReceiveEvent( event, time, msg );
	}
	if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP && msg.GetRemainingReadBits( ) == 64 ) {
		const float intensity = msg.ReadFloat( );
		const int	duration  = msg.ReadLong( );
		StartShake( intensity, duration );
	}
	return true;
}

void jkxScreenShake::StartShake( float intensity, int duration ) const {
	idPlayer *view = gameLocal.GetLocalPlayer( );
	if ( !view ) {
		return;
	}
	// Match idMultiplayerGame::Draw when following another player's view.
	if ( view->spectating && view->spectator != view->entityNumber ) {
		idEntity *follow =
			view->spectator >= 0 && view->spectator < MAX_CLIENTS ? gameLocal.entities[ view->spectator ] : NULL;
		if ( !follow || !follow->IsType( idPlayer::Type ) ) {
			return;
		}
		view = static_cast<idPlayer *>( follow );
	}
	if ( view->GetInstance( ) == GetInstance( ) ) {
		view->playerView.StartCameraShake( intensity * idMath::ClampFloat( 0.0f, 1.0f, g_screenShake.GetFloat( ) ),
										   duration );
	}
}
