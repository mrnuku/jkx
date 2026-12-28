// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Arena NPCs and animal mounts die once per entity spawn. Unlike players,
// neither needs an additional life identifier after the native spawn id.
inline void SendDisintegrationJK3MP( idActor &victim, int event, const idVec3 &point ) {
	if ( !gameLocal.isServer ) {
		return;
	}
	victim.StartDisintegration( point, gameLocal.time, event );
	byte	 buffer[ 12 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	for ( int i = 0; i < 3; ++i ) {
		msg.WriteFloat( point[ i ] );
	}
	victim.ServerSendInstanceEvent( event, &msg, false, -1 );
}

inline void ReceiveDisintegrationJK3MP( idActor &victim, int time, const idBitMsg &msg ) {
	if ( msg.GetRemainingReadBits( ) == 96 && gameLocal.isClient ) {
		idVec3 point;
		for ( int i = 0; i < 3; ++i ) {
			point[ i ] = msg.ReadFloat( );
		}
		victim.StartDisintegration( point, time );
	}
}
} // namespace jkx
