// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "ScreenShake.h"
#include "ShakePolicy.h"

CLASS_DECLARATION( idTarget, jkxScreenShake )
EVENT( EV_Activate, jkxScreenShake::Event_Activate )
END_CLASS

void jkxScreenShake::Event_Activate( idEntity *activator ) {
	const bool global = spawnArgs.GetInt( "globalshake", "1" ) != 0;
	if ( !IsUseInactive( ) && !spawnArgs.GetBool( "use_disabled" ) ) {
		// The activator does not restrict who receives the temporary event.
		Send( *this, EVENT_SCREENSHAKE, GetPhysics( )->GetOrigin( ), spawnArgs.GetFloat( "intensity", "10" ),
			  spawnArgs.GetInt( "duration", "800" ), global );
	}
}

void jkxScreenShake::Send( idEntity &source, int event, const idVec3 &origin, float intensity, int duration,
						   bool global ) {
	const int area = global ? -1 : gameLocal.pvs.GetPVSArea( origin );
	if ( !jkx::SendShake( gameLocal.GameVariant( ), gameLocal.isClient, global, area ) ) {
		return;
	}
	idBitMsg msg;
	byte	 buffer[ 16 ];
	msg.Init( buffer, sizeof( buffer ) );
	msg.WriteByte( GAME_UNRELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( &source ), 32 );
	msg.WriteByte( event );
	msg.WriteFloat( intensity );
	msg.WriteLong( duration );
	gameLocal.SendUnreliableMessagePVS( msg, &source, area );

	// The native message path excludes the listen server's local view.
	idPlayer *local = gameLocal.GetLocalPlayer( );
	if ( !local || local->GetInstance( ) != source.GetInstance( ) ) {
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
	idPlayerView::ShakeLocalView( source.GetInstance( ), intensity, duration );
}

bool jkxScreenShake::ClientReceiveEvent( int event, int time, const idBitMsg &msg ) {
	if ( event != EVENT_SCREENSHAKE ) {
		return idTarget::ClientReceiveEvent( event, time, msg );
	}
	Receive( *this, msg );
	return true;
}

void jkxScreenShake::Receive( const idEntity &source, const idBitMsg &msg ) {
	if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP && msg.GetRemainingReadBits( ) == 64 ) {
		const float intensity = msg.ReadFloat( );
		const int	duration  = msg.ReadLong( );
		idPlayerView::ShakeLocalView( source.GetInstance( ), intensity, duration );
	}
}
