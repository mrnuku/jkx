// Included by MultiplayerGame.cpp. Every route, including the listen host,
// resolves the sender, recipient and optional location on the server.
#include "ArenaChat.h"
#include "../../mp/ChatTokens.h"

static bool ArenaWatchingMP( idPlayer *player ) {
	return player->wantSpectate ||
		   ( gameLocal.gameType == GAME_DUEL && !gameLocal.mpGame.IsRankedParticipant( player ) );
}

static bool ArenaCanHearMP( idPlayer *sender, idPlayer *recipient, bool siege ) {
	return jkx::ArenaChatRecipientMP( gameLocal.GameVariant( ), gameLocal.gameType == GAME_DUEL, siege,
									  ArenaWatchingMP( sender ) || ( siege && sender->spectating ),
									  recipient &&
										  ( ArenaWatchingMP( recipient ) || ( siege && recipient->spectating ) ) );
}

// Q4 snapshots do not carry PERS_ATTACKER. Resolve the last damage source
// at server receipt, including hits since the client submitted its message.
// The old attacker-head timeout was disabled in both Raven clients.
static int ArenaAttackerMP( const idPlayer &sender ) {
	idEntityPtr<idEntity> ref;
	if ( !ref.SetSpawnId( sender.spawnArgs.GetInt( "arenaAttacker", "-1" ) ) ) {
		return -1;
	}
	const idEntity *attacker = ref.GetEntity( );
	return attacker && attacker->IsType( idPlayer::Type ) && attacker->GetInstance( ) == sender.GetInstance( )
			   ? attacker->entityNumber
			   : -1;
}

void idMultiplayerGame::ProcessArenaTell( int clientNum, int target, int spawnId, int order, const char *text ) {
	const int limit = Min( gameLocal.numClients, MAX_CLIENTS );
	if ( !gameLocal.isServer || !ArenaTeamsMP( ) || !gameState || clientNum < 0 || clientNum >= limit ||
		 !IsInGame( clientNum ) || gameLocal.IsClientTextMuted( clientNum ) ) {
		return;
	}
	idEntity *source	  = gameLocal.entities[ clientNum ];
	if ( !source || !source->IsType( idPlayer::Type ) ) {
		return;
	}
	if ( jkx::AttackerRequestMP( target, spawnId, order ) ) {
		target	= ArenaAttackerMP( *static_cast<idPlayer *>( source ) );
		spawnId = source->spawnArgs.GetInt( "arenaAttacker", "-1" );
	}
	if ( target < 0 || target >= limit || !IsInGame( target ) ) {
		return;
	}
	idEntity *destination = gameLocal.entities[ target ];
	if ( !destination || !destination->IsType( idPlayer::Type ) || gameLocal.GetSpawnId( destination ) != spawnId ) {
		return;
	}
	const mpGameState_t phase	= gameState->GetMPGameState( );
	const bool			command = order != jkx::ARENA_TELL_TEXT;
	if ( command ) {
		if ( phase == GAMEREVIEW || phase == NEXTGAME ) {
			return;
		}
		text = jkx::ArenaOrderMP( order );
	}
	if ( !text || !text[ 0 ] || idStr::Length( text ) >= MP_CHAT_TOKEN_TEXT_BYTES ) {
		return;
	}
	idPlayer  *sender = static_cast<idPlayer *>( source );
	const bool siege  = jkx::SiegeJK3MP( );
	const bool spectatorsOnly =
		ArenaWatchingMP( sender ) && !g_spectatorChat.GetBool( ) && ( phase == GAMEON || phase == SUDDENDEATH );
	const bool echo	   = jkx::ArenaTellEchoMP( command, clientNum == target, botManager.IsBot( clientNum ) );
	idStr	   message = S_COLOR_MAGENTA;
	if ( message.Length( ) + idStr::Length( text ) >= MP_CHAT_TOKEN_TEXT_BYTES ) {
		message.Clear( );
	}
	message += text;
	for ( int i = 0; i < ( echo ? 2 : 1 ); ++i ) {
		idPlayer *to = i ? sender : static_cast<idPlayer *>( destination );
		if ( to->IsPlayerMuted( sender ) || ( spectatorsOnly && !ArenaWatchingMP( to ) ) ||
			 !ArenaCanHearMP( sender, to, siege ) ) {
			continue;
		}
		idStr name = va( "^0[%s^0]", gameLocal.userInfo[ clientNum ].GetString( "ui_name" ) );
		if ( gameLocal.IsTeamGame( ) && !sender->spectating && !sender->wantSpectate && !to->wantSpectate &&
			 sender->team == to->team ) {
			const char *location = locations.NameForPlayer( sender->GetPhysics( )->GetOrigin( ), true );
			if ( jkx::TeamLocationFitsChat( name.Length( ), message.Length( ), idStr::Length( location ) ) ) {
				name += " (";
				name += location;
				name += ")";
			}
		}
		if ( name.Length( ) >= 128 || name.Length( ) + message.Length( ) >= 240 ) {
			continue;
		}
		if ( gameLocal.isListenServer && to->entityNumber == gameLocal.localClientNum ) {
			AddChatLine( "%s^0: %s\n", name.c_str( ), message.c_str( ) );
		} else {
			// A public multi-view demo can be replayed as any recipient.
			// Keep private lines out of its reliable message stream.
			idBitMsg msg;
			byte	 buffer[ 256 ];
			msg.Init( buffer, sizeof( buffer ) );
			msg.WriteByte( GAME_RELIABLE_MESSAGE_CHAT );
			msg.WriteString( name );
			msg.WriteString( message );
			msg.WriteString( "" );
			networkSystem->ServerSendReliableMessageNoDemo( to->entityNumber, msg );
		}
	}
}
