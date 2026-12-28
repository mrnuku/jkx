// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Match idEntity::ServerSendInstanceEvent for one viewer entering an arena.
// The sample owns its timestamp. The receiver aligns before reading params.
inline void BeginInitialEventMP( idBitMsg &msg, const idEntity &source, int event, int time, int bytes ) {
	msg.BeginWriting( );
	msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( &source ), 32 );
	msg.WriteByte( event );
	msg.WriteLong( time );
	msg.WriteBits( bytes, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	msg.WriteByteAlign( );
}

// Live updates belong to the instance. Replay an existing payload only to
// the joining client so it cannot overwrite another viewer's newer state.
inline void SendInstanceOrInitialMP( const idEntity &source, int clientNum, int event, const idBitMsg &msg ) {
	if ( clientNum < 0 ) {
		source.ServerSendInstanceEvent( event, &msg, false, -1 );
		return;
	}
	byte	 data[ 16 + MAX_EVENT_PARAM_SIZE ];
	idBitMsg initial;
	initial.Init( data, sizeof( data ) );
	BeginInitialEventMP( initial, source, event, gameLocal.time, msg.GetSize( ) );
	initial.WriteData( msg.GetData( ), msg.GetSize( ) );
	networkSystem->ServerSendReliableMessage( clientNum, initial );
}

} // namespace jkx
