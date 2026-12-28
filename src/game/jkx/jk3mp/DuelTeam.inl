// Copyright (C) 2026 JKX
// Included by mp/Player.cpp. Requests name only a role, never another player.
#include "../mp/ArenaTeam.h"

void jkxMultiplayerPlayer::TeamCommandMP( int request ) {
	static_assert( EVENT_ARENA_TEAM < 256 );
	if ( gameLocal.isClient ) {
		byte	 data[ 1 ];
		idBitMsg msg;
		msg.Init( data, sizeof( data ) );
		msg.BeginWriting( );
		msg.WriteByte( request );
		ClientSendRequestEvent( EVENT_ARENA_TEAM, &msg );
	} else {
		gameLocal.mpGame.RequestTeamMP( this, request, false );
	}
}

void jkxMultiplayerPlayer::DuelTeamCommand( const idCmdArgs &args ) {
	rvDuelGameState *duel = static_cast<rvDuelGameState *>( gameLocal.mpGame.GetGameState( ) );
	if ( !duel || !rvDuelGameState::PowerDuel( ) ) {
		return;
	}
	static const char *const teams[] = { "free", "single", "double" };
	if ( args.Argc( ) != 2 ) {
		const jkx::duelTeam_t role = gameLocal.isClient ? replicatedDuelTeam : duel->GetDuelTeam( entityNumber );
		gameLocal.Printf( "duelteam %s\n", role == jkx::duelTeam_t::UNASSIGNED ? "free" : teams[ int( role ) ] );
		return;
	}
	for ( int i = 0; i < 3; i++ ) {
		if ( idStr::Icmp( args.Argv( 1 ), teams[ i ] ) ) {
			continue;
		}
		if ( gameLocal.isClient ) {
			byte	 data[ 1 ];
			idBitMsg msg;
			msg.Init( data, sizeof( data ) );
			msg.BeginWriting( );
			msg.WriteByte( i );
			ClientSendRequestEvent( EVENT_DUEL_TEAM, &msg );
		} else {
			duel->ChangeDuelTeam( this, static_cast<jkx::duelTeam_t>( i ) );
		}
		return;
	}
	gameLocal.Printf( "duelteam [free|single|double]\n" );
}

bool jkxMultiplayerPlayer::ServerReceiveEvent( int event, int time, const idBitMsg &msg ) {
	if ( event == EVENT_ARENA_TEAM ) {
		if ( !msg.IsReadOverflowed( ) && msg.GetRemainingReadBits( ) == 8 ) {
			const int request = msg.ReadByte( );
			if ( jkx::ValidTeamRequestMP( request ) &&
				 gameLocal.CheckClientReliableFlood( entityNumber, RELIABLE_FLOOD_READY,
													 RELIABLE_FLOOD_READY_DELAY ) ) {
				gameLocal.mpGame.RequestTeamMP( this, request, false );
			}
		}
		return true;
	}
	if ( event == EVENT_PRIVATE_DUEL ) {
		if ( !msg.IsReadOverflowed( ) && msg.GetRemainingReadBits( ) == 8 && msg.ReadByte( ) == 0 &&
			 gameLocal.CheckClientReliableFlood( entityNumber, RELIABLE_FLOOD_EMOTE, RELIABLE_FLOOD_EMOTE_DELAY ) ) {
			EngageDuelMP( );
		}
		return true;
	}
	if ( event == EVENT_DUEL_TAUNT ) {
		// ServerProcessEntityNetworkEventQueue has already verified the sender
		// owns this player. Only the gesture number may come from the client.
		if ( GetGameTitle( ) == jkx::GAME_JK3 && !msg.IsReadOverflowed( ) && msg.GetRemainingReadBits( ) == 8 ) {
			const int request = msg.ReadByte( );
			if ( request >= jkx::TAUNT_BOW && request <= jkx::TAUNT_GLOAT &&
				 gameLocal.CheckClientReliableFlood( entityNumber, RELIABLE_FLOOD_EMOTE,
													 RELIABLE_FLOOD_EMOTE_DELAY ) ) {
				RequestTaunt( static_cast<jkx::taunt_t>( request ) );
			}
		}
		return true;
	}
	if ( event != EVENT_DUEL_TEAM ) {
		return idPlayer::ServerReceiveEvent( event, time, msg );
	}
	if ( rvDuelGameState::PowerDuel( ) && !msg.IsReadOverflowed( ) && msg.GetRemainingReadBits( ) == 8 ) {
		rvDuelGameState *duel = static_cast<rvDuelGameState *>( gameLocal.mpGame.GetGameState( ) );
		if ( duel ) {
			duel->ChangeDuelTeam( this, static_cast<jkx::duelTeam_t>( msg.ReadByte( ) ) );
		}
	}
	return true;
}
