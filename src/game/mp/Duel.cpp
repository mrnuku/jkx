//----------------------------------------------------------------
// Duel.cpp
//
// openQ4 Duel, carried over from Quake Live.
//----------------------------------------------------------------

#include "../../idlib/precompiled.h"
#pragma hdrstop

#include "../Game_local.h"
#include "../jkx/jk3mp/DuelSettings.h"
#include "../jkx/mp/DuelQueue.h"
#include "../jkx/mp/DuelReview.h"
#include "../jkx/mp/ServerSettings.h"
#include "Duel.h"

bool rvDuelGameState::PowerDuel( ) {
	return gameLocal.gameType == GAME_DUEL && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP &&
		   gameLocal.serverInfo.GetBool( "si_powerDuel" ) && !gameLocal.mpGame.IsManagedMatch( );
}

gameStateType_t rvDuelGameState::type = GS_DUEL;

// Reliable cvar deltas also reach late joiners. Keep the native Duel state
// packet intact and never infer a result from the next lineup's scores.
static const int duelFeedFlags = CVAR_GAME | CVAR_INTEGER | CVAR_NETWORKSYNC | CVAR_ROM;
static idCVar	 g_jkxDuelWinner( "g_jkxDuelWinner", "0", duelFeedFlags, "Arena Duel winner spawn ID" );
static idCVar	 g_jkxDuelFirst( "g_jkxDuelFirst", "0", duelFeedFlags, "First Duel health sample spawn ID" );
static idCVar	 g_jkxDuelSecond( "g_jkxDuelSecond", "0", duelFeedFlags, "Second Duel health sample spawn ID" );
static idCVar	 g_jkxDuelHealth1( "g_jkxDuelHealth1", "0", duelFeedFlags, "First duelist health" );
static idCVar	 g_jkxDuelHealth2( "g_jkxDuelHealth2", "0", duelFeedFlags, "Second duelist health" );

void rvDuelGameState::PublishWinnerMP( const idPlayer *winner ) {
	if ( gameLocal.isServer && gameLocal.mpGame.ArenaIntermissionMP( ) ) {
		g_jkxDuelWinner.SetInteger( winner ? gameLocal.GetSpawnId( winner ) : 0 );
	}
}

idPlayer *rvDuelGameState::ReviewWinnerMP( ) const {
	if ( currentState != GAMEREVIEW || PowerDuel( ) || !gameLocal.mpGame.ArenaIntermissionMP( ) ) {
		return NULL;
	}
	const int identity = g_jkxDuelWinner.GetInteger( );
	for ( int i = 0; i < 2; ++i ) {
		idPlayer *actor = contenders[ i ] >= 0 ? gameLocal.GetClientByNum( contenders[ i ] ) : NULL;
		if ( actor &&
			 jkx::DuelIdentityMP( contenders[ i ], actor->entityNumber, identity, gameLocal.GetSpawnId( actor ) ) ) {
			return actor;
		}
	}
	return NULL;
}

void rvDuelGameState::PublishHealthJK3MP( ) {
	// CheckTournament sends both healths when enabled, independently of
	// visibility. Only changed samples need a new reliable update.
	idPlayer *players[ 2 ] = { };
	for ( int i = 0; i < 2; ++i ) {
		const int slot = contenders[ i ];
		if ( slot >= 0 && gameLocal.mpGame.IsInGame( slot ) ) {
			players[ i ] = gameLocal.GetClientByNum( slot );
		}
	}
	const bool active  = players[ 0 ] && players[ 1 ] && !players[ 0 ]->spectating && !players[ 1 ]->spectating;
	const bool publish = jkx::DuelHealthFeedJK3MP( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP, PowerDuel( ),
												   gameLocal.serverInfo.GetInt( "g_showDuelHealths" ), active );
	for ( int i = 0; i < 2; ++i ) {
		idCVar	 &identity = i ? g_jkxDuelSecond : g_jkxDuelFirst;
		idCVar	 &value	   = i ? g_jkxDuelHealth2 : g_jkxDuelHealth1;
		const int spawn	   = publish ? gameLocal.GetSpawnId( players[ i ] ) : 0;
		const int health   = publish ? players[ i ]->health : 0;
		if ( identity.GetInteger( ) != spawn ) {
			identity.SetInteger( spawn );
		}
		if ( value.GetInteger( ) != health ) {
			value.SetInteger( health );
		}
	}
}

int rvDuelGameState::PublishedHealthJK3MP( const idPlayer &actor ) const {
	if ( !gameLocal.mpGame.ArenaIntermissionMP( ) || PowerDuel( ) || contenders[ 0 ] < 0 || contenders[ 1 ] < 0 ) {
		return -1;
	}
	const int seat	   = contenders[ 0 ] == actor.entityNumber ? 0 : 1;
	const int identity = ( seat ? g_jkxDuelSecond : g_jkxDuelFirst ).GetInteger( );
	if ( !jkx::DuelIdentityMP( contenders[ seat ], actor.entityNumber, identity, gameLocal.GetSpawnId( &actor ) ) ) {
		return -1;
	}
	return Max( 0, ( seat ? g_jkxDuelHealth2 : g_jkxDuelHealth1 ).GetInteger( ) );
}

/*
================
rvDuelGameState::rvDuelGameState
================
*/
rvDuelGameState::rvDuelGameState( bool allocPrevious ) : rvDMGameState( allocPrevious ) {
	Clear();

	trackPrevious = allocPrevious;
}

/*
================
rvDuelGameState::Clear
================
*/
void rvDuelGameState::Clear( void ) {
	rvGameState::Clear();

	contenders[ 0 ] = -1;
	contenders[ 1 ] = -1;
	previousContenders[ 0 ] = -1;
	previousContenders[ 1 ] = -1;
	contenders[ 2 ]			= -1;
	previousContenders[ 2 ] = -1;
	for ( jkx::duelTeam_t &role : duelTeam ) {
		role = jkx::duelTeam_t::UNASSIGNED;
	}
	forfeitingContender = -1;
	turnoverCancelled = false;
	roundLoser				= -1;
	powerDuelEnded			= false;
	rotateAfter				= 0;
	for ( int &deadline : switchDuelTeamTime ) {
		deadline = 0;
	}
	for ( bool &lost : eliminated ) {
		lost = false;
	}
	queue.Clear( );
	if ( trackPrevious && gameLocal.isServer && gameLocal.mpGame.ArenaIntermissionMP( ) ) {
		PublishWinnerMP( NULL );
		PublishHealthJK3MP( );
	}
}

void rvDuelGameState::PackState( idBitMsg &msg ) {
	rvGameState::PackState( msg );
	msg.WriteByte( contenders[ 0 ] < 0 ? 255 : contenders[ 0 ] );
	msg.WriteByte( contenders[ 1 ] < 0 ? 255 : contenders[ 1 ] );
	if ( PowerDuel( ) ) {
		msg.WriteByte( contenders[ 2 ] < 0 ? 255 : contenders[ 2 ] );
	}
}

void rvDuelGameState::SendState( const idMessageSender &sender, int clientNum ) {
	assert( ( gameLocal.isServer || gameLocal.isRepeater ) && trackPrevious );
	if ( clientNum == -1 && *this == *previousGameState && contenders[ 0 ] == previousContenders[ 0 ] &&
		 contenders[ 1 ] == previousContenders[ 1 ] && contenders[ 2 ] == previousContenders[ 2 ] ) {
		return;
	}
	idBitMsg msg;
	byte buffer[ MAX_GAME_MESSAGE_SIZE ];
	msg.Init( buffer, sizeof( buffer ) );
	msg.WriteByte( GAME_RELIABLE_MESSAGE_GAMESTATE );
	WriteState( msg );
	sender.Send( msg );
	if ( clientNum == -1 ) {
		msg.ReadByte();
		ReceiveState( msg );
	}
}

void rvDuelGameState::ReceiveState( const idBitMsg &msg ) {
	// The base header is 16 bytes, followed by the active format's slots. Decode
	// into a temporary base state so malformed seats cannot partly change phase.
	if ( msg.GetRemainingReadBits( ) != ( 16 + SeatCount( ) ) * 8 ) {
		gameLocal.Warning( "Ignoring malformed Duel state length" );
		return;
	}
	rvGameState decoded( false );
	if ( !decoded.BaseUnpackState( msg ) ) {
		return;
	}
	const int first = msg.ReadByte();
	const int second = msg.ReadByte();
	const int third	 = PowerDuel( ) ? msg.ReadByte( ) : 255;
	if ( ( third != 255 && ( third >= MAX_CLIENTS || third == first || third == second ) ) ||
		 ( first >= MAX_CLIENTS && first != 255 ) || ( second >= MAX_CLIENTS && second != 255 ) ||
		 ( first == second && first != 255 ) || decoded.GetMPGameState( ) < INACTIVE ||
		 decoded.GetMPGameState( ) > NEXTGAME || decoded.GetNextMPGameState( ) < INACTIVE ||
		 decoded.GetNextMPGameState( ) > NEXTGAME || decoded.GetNextMPGameStateTime( ) < 0 ||
		 decoded.GetOvertimeMsec( ) < 0 || decoded.GetOvertimeStartTime( ) < 0 ) {
		gameLocal.Warning( "Ignoring invalid Duel state" );
		return;
	}
	rvGameState::operator=( decoded );
	contenders[ 0 ] = first == 255 ? -1 : first;
	contenders[ 1 ] = second == 255 ? -1 : second;
	contenders[ 2 ] = third == 255 ? -1 : third;
	if ( gameLocal.localClientNum >= 0 ) {
		GameStateChanged();
	}
	*previousGameState = *this;
	previousContenders[ 0 ] = contenders[ 0 ];
	previousContenders[ 1 ] = contenders[ 1 ];
	previousContenders[ 2 ] = contenders[ 2 ];
}

/*
================
rvDuelGameState::GetQueuePosition

1 for next up, 2 for the one after, and so on.  0 means not queued.
================
*/
int rvDuelGameState::GetQueuePosition( int clientNum ) const {
	int i;

	for ( i = 0; i < queue.Num(); i++ ) {
		if ( queue[ i ] == clientNum ) {
			return i + 1;
		}
	}

	return 0;
}

void rvDuelGameState::RestoreQueueMP( int slot, int seat, int position ) {
	if ( slot < 0 || slot >= MAX_CLIENTS || !gameLocal.isServer || gameLocal.gameType != GAME_DUEL ||
		 !jkx::RegularDuelQueueMP( gameLocal.GameVariant( ), gameLocal.mpGame.IsManagedMatch( ), PowerDuel( ) ) ||
		 IsContender( slot ) || GetQueuePosition( slot ) ) {
		return;
	}
	if ( seat == 0 || seat == 1 ) {
		if ( contenders[ seat ] < 0 ) {
			contenders[ seat ]	   = slot;
			queueAdmission[ slot ] = 0;
			return;
		}
		// A delayed reconnect must not evict an active contestant.
		position = 1;
	}
	if ( position > 0 ) {
		int index = 0;
		while ( index < queue.Num( ) && !jkx::DuelQueueBeforeMP( position, queueAdmission[ queue[ index ] ] ) ) {
			index++;
		}
		queueAdmission[ slot ] = position;
		queue.Insert( slot, index );
	}
}

/*
================
rvDuelGameState::UpdateQueue

Keeps the waiting list honest: everyone who wants to play and is not one of
the two contenders joins the back of the queue, and anyone who has left or
gone to spectate by choice drops off it.
================
*/
void rvDuelGameState::UpdateQueue( void ) {
	int i;
	const bool arena =
		jkx::RegularDuelQueueMP( gameLocal.GameVariant( ), gameLocal.mpGame.IsManagedMatch( ), PowerDuel( ) );

	// drop stale entries
	for ( i = queue.Num() - 1; i >= 0; i-- ) {
		idEntity *ent = gameLocal.entities[ queue[ i ] ];

		if ( !ent || !ent->IsType( idPlayer::GetClassType( ) ) || static_cast<idPlayer *>( ent )->wantSpectate ||
			 ( arena && !gameLocal.mpGame.IsInGame( queue[ i ] ) ) ) {
			queue.RemoveIndex( i );
		}
	}

	for ( i = 0; i < SeatCount( ); i++ ) {
		if ( contenders[ i ] < 0 ) {
			continue;
		}

		idEntity *ent = gameLocal.entities[ contenders[ i ] ];
		if ( !ent || !ent->IsType( idPlayer::GetClassType( ) ) || static_cast<idPlayer *>( ent )->wantSpectate ||
			 ( arena && !gameLocal.mpGame.IsInGame( contenders[ i ] ) ) ) {
			contenders[ i ] = -1;
			eliminated[ i ] = false;
		}
	}

	// enrol anyone new who wants in
	for ( i = 0; i < gameLocal.numClients; i++ ) {
		idEntity *ent = gameLocal.entities[ i ];

		if ( !ent || !ent->IsType( idPlayer::GetClassType() ) ) {
			continue;
		}

		idPlayer *p = static_cast< idPlayer * >( ent );
		// RequestTeamMP marks dedicated scoreboard and follow spectators
		// as voluntary observers. Waiting contenders are only spectating.
		if ( p->wantSpectate || ( arena && ( !gameLocal.mpGame.IsInGame( i ) || p->IsFakeClient( ) ) ) ) {
			continue;
		}

		if ( IsContender( i ) ) {
			continue;
		}

		if ( GetQueuePosition( i ) == 0 ) {
			const int seated	= ( contenders[ 0 ] >= 0 ) + ( contenders[ 1 ] >= 0 );
			queueAdmission[ i ] = arena && seated + queue.Num( ) < 2 && currentState != GAMEREVIEW ? -1 : 0;
			queue.Append( i );
		}
	}
}

void rvDuelGameState::RotatePowerLosers( ) {
	// RemovePowerDuelLosers moves every defeated player to the back.
	// If nobody died, the timeout instead removes the ranked lone seat.
	for ( int i = 0; i < 3; ++i ) {
		if ( eliminated[ i ] || ( roundLoser >= 0 && contenders[ i ] == roundLoser ) ) {
			contenders[ i ] = -1;
		}
		eliminated[ i ] = false;
	}
	powerDuelEnded = false;
	roundLoser	   = -1;
	UpdateQueue( );
}

void rvDuelGameState::AddPowerDuelPlayers( ) {
	if ( powerDuelEnded ) {
		return;
	}
	// A partner death alone never opens a seat. If the sole remaining
	// partner (or the lone opponent) leaves, the next complete lineup
	// must not inherit the previous death as a permanent respawn veto.
	if ( currentState == GAMEON && ( eliminated[ 1 ] || eliminated[ 2 ] ) &&
		 ( contenders[ 0 ] < 0 || contenders[ 1 ] < 0 || contenders[ 2 ] < 0 ) ) {
		RotatePowerLosers( );
	}
	jkx::powerDuelCount_t total;
	jkx::powerDuelCount_t active;
	for ( jkx::duelTeam_t role : duelTeam ) {
		total.Add( role );
	}
	// An eliminated player can already have requested a different role for next round.
	bool reset = currentState == GAMEON;
	for ( int i = 0; i < 3; i++ ) {
		if ( contenders[ i ] >= 0 ) {
			const int		slot   = contenders[ i ];
			const idPlayer *player = gameLocal.GetClientByNum( slot );
			if ( !player ||
				 !jkx::PowerDuelActive( gameLocal.mpGame.IsInGame( slot ), player->spectating || player->wantSpectate,
										player->health, eliminated[ i ] ) ) {
				reset = false;
			}
			active.Add( i == 0 ? jkx::duelTeam_t::LONE : jkx::duelTeam_t::DOUBLE );
		}
	}
	for ( int i = 0; i < queue.Num( ); i++ ) {
		jkx::duelTeam_t &role = duelTeam[ queue[ i ] ];
		if ( role == jkx::duelTeam_t::UNASSIGNED ) {
			role = total.InitialTeam( );
			total.Add( role );
		}
	}
	// CheckTournament reopens a live lineup only when an entire side is missing.
	// Losing one partner leaves the remaining pair member in play.
	if ( currentState == GAMEON && active.loners && active.doubles ) {
		return;
	}
	while ( !active.Complete( ) ) {
		jkx::duelTeam_t waiting[ MAX_CLIENTS ];
		for ( int i = 0; i < queue.Num( ); i++ ) {
			waiting[ i ] = gameLocal.mpGame.IsInGame( queue[ i ] ) ? duelTeam[ queue[ i ] ] : jkx::duelTeam_t::FREE;
		}
		const int next = jkx::NextPowerDuelPlayer( active, waiting, queue.Num( ) );
		if ( next < 0 ) {
			return;
		}
		const int			  slot = queue[ next ];
		const jkx::duelTeam_t role = duelTeam[ slot ];
		const int			  seat = role == jkx::duelTeam_t::LONE ? 0 : ( contenders[ 1 ] < 0 ? 1 : 2 );
		contenders[ seat ]		   = slot;
		queue.RemoveIndex( next );
		active.Add( role );
		static_cast<idPlayer *>( gameLocal.entities[ slot ] )->forceRespawn = true;
	}
	if ( reset ) {
		// G_ResetDuelists starts the restored lineup together. Use the same
		// server spawn pass as the promoted player without scoring deaths.
		for ( int slot : contenders ) {
			static_cast<idPlayer *>( gameLocal.entities[ slot ] )->forceRespawn = true;
		}
	}
}

/*
================
DuelChallengerAllowed
================
*/
static bool DuelChallengerAllowed( int slot, bool direct ) {
	if ( gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP || gameLocal.mpGame.IsManagedMatch( ) ) {
		return true;
	}
	const idPlayer *player = static_cast<const idPlayer *>( gameLocal.entities[ slot ] );
	const bool		pingOK =
		botManager.IsBot( slot ) ||
		jkx::DuelPingAllowedJK3MP( jkx::g_allowHighPingDuelist.GetBool( ), networkSystem->ServerGetClientPing( slot ) );
	return jkx::DuelAdmissionMP( gameLocal.GameVariant( ), direct, player->isChatting, gameLocal.time,
								 player->spawnedTime, pingOK );
}

void rvDuelGameState::PromoteFromQueue( void ) {
	int i;

	for ( i = 0; i < 2 && queue.Num() > 0; i++ ) {
		if ( contenders[ i ] >= 0 ) {
			continue;
		}

		int waiting = 0;
		while ( waiting < queue.Num( ) &&
				!DuelChallengerAllowed( queue[ waiting ], queueAdmission[ queue[ waiting ] ] < 0 ) ) {
			++waiting;
		}
		if ( waiting == queue.Num( ) ) {
			return;
		}
		contenders[ i ] = queue[ waiting ];
		queueAdmission[ contenders[ i ] ] = 0;
		if ( currentState == GAMEON ) {
			// UpdateQueue checked the entity and its request to play this frame.
			static_cast<idPlayer *>( gameLocal.entities[ contenders[ i ] ] )->forceRespawn = true;
		}
		queue.RemoveIndex( waiting );
		idEntity *promoted = gameLocal.entities[ contenders[ i ] ];
		if ( promoted && promoted->IsType( idPlayer::GetClassType() ) ) {
			idPlayer *p = static_cast< idPlayer * >( promoted );
			if ( p->GetReady() || p->forcedReady ) {
				p->SetReady( false );
				p->forcedReady = false;
				if ( p->entityNumber == gameLocal.localClientNum ) {
					gameLocal.mpGame.ClearLocalReadyUI();
				}
			}
		}
		if ( ( currentState == GAMEON || currentState == GAMEREVIEW ) &&
			 jkx::RegularDuelQueueMP( gameLocal.GameVariant( ), gameLocal.mpGame.IsManagedMatch( ), PowerDuel( ) ) ) {
			// CheckTournament makes one AddTournamentPlayer call per frame.
			return;
		}
	}
}

/*
================
rvDuelGameState::PreferHumanContenders

Bots keep a duel server from standing empty; they must never be the reason a
person cannot play.  Casual Duel only starts its countdown with a human in a
seat, and seats change only between matches, so two seated bots used to hold
a joining human in the queue for good: warmup never ended, so the rotation
that would have let them in never ran.  A bot in a seat while a human waits
goes to the back of the queue and the first waiting human takes the seat.
================
*/
void rvDuelGameState::PreferHumanContenders( void ) {
	for ( int seat = 0; seat < 2; seat++ ) {
		if ( contenders[ seat ] < 0 || !botManager.IsBot( contenders[ seat ] ) ) {
			continue;
		}

		int waiting = -1;
		for ( int i = 0; i < queue.Num(); i++ ) {
			if ( !botManager.IsBot( queue[ i ] ) && DuelChallengerAllowed( queue[ i ], false ) ) {
				waiting = i;
				break;
			}
		}
		if ( waiting < 0 ) {
			return;
		}

		const int bot = contenders[ seat ];
		const int human = queue[ waiting ];
		contenders[ seat ] = human;
		queueAdmission[ human ] = 0;
		queue.RemoveIndex( waiting );
		queue.Append( bot );

		// The person was held in spectator by the loop at the end of Run();
		// ask for the respawn their join would have made, and clear any stale
		// readiness on either player across the seat swap.  The bot is put
		// back in spectator by the same loop on this frame.
		idEntity *ent = gameLocal.entities[ human ];
		if ( ent && ent->IsType( idPlayer::GetClassType() ) ) {
			idPlayer *humanPlayer = static_cast< idPlayer * >( ent );
			humanPlayer->forceRespawn = true;
			if ( humanPlayer->GetReady() || humanPlayer->forcedReady ) {
				humanPlayer->SetReady( false );
				humanPlayer->forcedReady = false;
				if ( humanPlayer->entityNumber == gameLocal.localClientNum ) {
					gameLocal.mpGame.ClearLocalReadyUI();
				}
			}
		}
		idEntity *botEnt = gameLocal.entities[ bot ];
		if ( botEnt && botEnt->IsType( idPlayer::GetClassType() ) ) {
			idPlayer *botPlayer = static_cast< idPlayer * >( botEnt );
			botPlayer->SetReady( false );
			botPlayer->forcedReady = false;
		}
	}
}

/*
================
rvDuelGameState::RotateLoser

Winner stays on.  When a match ends the loser goes to the back of the queue
and the next challenger takes their place.
================
*/
void rvDuelGameState::RotateLoser( void ) {
	idPlayer *first, *second, *loser;

	if ( contenders[ 0 ] < 0 || contenders[ 1 ] < 0 ) {
		return;
	}

	first = static_cast< idPlayer * >( gameLocal.entities[ contenders[ 0 ] ] );
	second = static_cast< idPlayer * >( gameLocal.entities[ contenders[ 1 ] ] );

	if ( first == NULL || second == NULL ) {
		return;
	}
	if ( gameLocal.mpGame.IsManagedMatch() ) {
		// A validated forfeit retires its actor even while they lead on frags.
		// An unresolved terminal identity must never become a score-based win.
		if ( turnoverCancelled || forfeitingContender == -2 ) {
			return;
		}
		const int firstScore = gameLocal.mpGame.GetScore( first );
		const int secondScore = gameLocal.mpGame.GetScore( second );
		const int losingSlot = forfeitingContender >= 0 ? forfeitingContender :
			( firstScore == secondScore ? -1 :
				( firstScore < secondScore ? contenders[ 0 ] : contenders[ 1 ] ) );
		if ( gameLocal.mpGame.RotateManagedDuelQueue( contenders[ 0 ],
			contenders[ 1 ], losingSlot ) ) {
			for ( int index = 0; index < 2; ++index ) {
				if ( losingSlot < 0 || contenders[ index ] == losingSlot ) {
					contenders[ index ] = -1;
				}
			}
		}
		return;
	}

	// Raven retires the loser even when alone in line. AddTournamentPlayer
	// may immediately re-admit them, subject to the same eligibility gates.
	if ( queue.Num( ) == 0 && !jkx::RegularDuelQueueMP( gameLocal.GameVariant( ), false, PowerDuel( ) ) ) {
		return;
	}

	if ( IsContender( roundLoser ) ) {
		const int seat = contenders[ 0 ] == roundLoser ? 0 : 1;
		queue.Append( roundLoser );
		contenders[ seat ] = -1;
		return;
	}

	// openQ4 MP-12 (match commands): a forfeit retires its player, also from a
	// tied score (a casual forfeit is refused to the player who leads)
	if ( forfeitingContender >= 0 && ( forfeitingContender == contenders[ 0 ] ||
		forfeitingContender == contenders[ 1 ] ) ) {
		const int seat = forfeitingContender == contenders[ 0 ] ? 0 : 1;
		queue.Append( contenders[ seat ] );
		contenders[ seat ] = -1;
		return;
	}

	if ( gameLocal.mpGame.GetScore( first ) == gameLocal.mpGame.GetScore( second ) ) {
		// a drawn duel puts both back in line, as Quake Live does
		queue.Append( contenders[ 0 ] );
		queue.Append( contenders[ 1 ] );
		contenders[ 0 ] = -1;
		contenders[ 1 ] = -1;
		return;
	}

	if ( gameLocal.mpGame.GetScore( first ) < gameLocal.mpGame.GetScore( second ) ) {
		loser = first;
		contenders[ 0 ] = -1;
	} else {
		loser = second;
		contenders[ 1 ] = -1;
	}

	queue.Append( loser->entityNumber );
}

/*
================
rvDuelGameState::NewState
================
*/
bool rvDuelGameState::NewState( mpGameState_t newState ) {
	if ( !rvDMGameState::NewState( newState ) ) {
		return false;
	}

	if ( gameLocal.isClient ) {
		return true;
	}

	// CheckIntermissionExit rotates the lineup during review, independently
	// of the later map restart. Native Duel rotates at NEXTGAME.
	if ( newState == WARMUP || newState == GAMEON || newState == NEXTGAME ) {
		PublishWinnerMP( NULL );
	}
	if ( newState == GAMEREVIEW && gameLocal.mpGame.ArenaIntermissionMP( ) ) {
		rotateAfter = gameLocal.time + 2000;
	} else if ( newState == NEXTGAME && !gameLocal.mpGame.ArenaIntermissionMP( ) ) {
		if ( PowerDuel( ) ) {
			RotatePowerLosers( );
		} else {
			RotateLoser( );
		}
	} else if ( newState == WARMUP ) {
		rotateAfter	   = 0;
		powerDuelEnded = false;
		for ( bool &lost : eliminated ) {
			lost = false;
		}
		roundLoser			= -1;
		forfeitingContender = -1;
		turnoverCancelled = false;
	}
	return true;
}

/*
================
rvDuelGameState::ClientDisconnect
================
*/
void rvDuelGameState::ClientDisconnect( idPlayer* player ) {
	int i;

	rvDMGameState::ClientDisconnect( player );

	if ( player == NULL ) {
		return;
	}

	if ( gameLocal.isServer && g_jkxDuelWinner.GetInteger( ) == gameLocal.GetSpawnId( player ) ) {
		PublishWinnerMP( NULL );
	}
	for ( i = 0; i < SeatCount( ); i++ ) {
		if ( contenders[ i ] == player->entityNumber ) {
			contenders[ i ] = -1;
			eliminated[ i ] = false;
		}
	}

	duelTeam[ player->entityNumber ]		   = jkx::duelTeam_t::UNASSIGNED;
	if ( roundLoser == player->entityNumber ) {
		roundLoser = -1;
	}
	switchDuelTeamTime[ player->entityNumber ] = 0;
	i = GetQueuePosition( player->entityNumber );
	if ( i > 0 ) {
		queue.RemoveIndex( i - 1 );
	}
}

/*
================
rvDuelGameState::AllowRespawn

Vetoing the respawn is what keeps the queue out of the arena.  The loop at the
end of Run() only puts a waiting player back into spectator after they have
already been spawned, which costs a spawn point, a spawn effect and a KillBox
every time their respawn timer comes round.
================
*/
bool rvDuelGameState::AllowRespawn( idPlayer* player ) {
	if ( player == NULL ) {
		return false;
	}

	// before the seats are filled there is nothing to keep anyone out of
	if ( !PowerDuel( ) && !gameLocal.mpGame.ArenaIntermissionMP( ) && contenders[ 0 ] < 0 && contenders[ 1 ] < 0 ) {
		return rvDMGameState::AllowRespawn( player );
	}

	if ( !IsContender( player->entityNumber ) ) {
		return false;
	}

	if ( PowerDuel( ) && currentState == GAMEON ) {
		for ( int i = 0; i < 3; i++ ) {
			if ( contenders[ i ] == player->entityNumber && eliminated[ i ] ) {
				return false;
			}
		}
	}
	return rvDMGameState::AllowRespawn( player );
}

void rvDuelGameState::PlayerDeath( idPlayer *dead, idPlayer *killer ) {
	rvDMGameState::PlayerDeath( dead, killer );
	if ( !gameLocal.isServer || !PowerDuel( ) || !dead || currentState != GAMEON || PowerDuelOver( ) ) {
		return;
	}
	for ( int i = 0; i < 3; i++ ) {
		if ( contenders[ i ] != dead->entityNumber || eliminated[ i ] ) {
			continue;
		}
		eliminated[ i ]				  = true;
		const int		other		  = i == 1 ? 2 : 1;
		const int		slot		  = contenders[ other ];
		const idPlayer *partner		  = slot >= 0 ? gameLocal.GetClientByNum( slot ) : NULL;
		const bool		livingPartner = partner && jkx::PowerDuelActive( gameLocal.mpGame.IsInGame( slot ),
																		 partner->spectating || partner->wantSpectate,
																		 partner->health, eliminated[ other ] );
		if ( jkx::PowerDuelDecided( i, livingPartner ) ) {
			// Award the actual living players before a role change, departure
			// or slot reuse. The review delay cannot reopen the result.
			powerDuelEnded = true;
			AdjustTournamentScoresJK3( );
		}
		return;
	}
}

/*
================
rvDuelGameState::Run

Everything above the queue is plain deathmatch: Duel is deathmatch with the
arena restricted to two people at a time.
================
*/
void rvDuelGameState::Run( void ) {
	int i;

	// Seed the two seats before the base state machine runs.  WARMUP can become
	// COUNTDOWN inside rvDMGameState::Run() on the very frame the second player
	// joins; doing this afterwards misses the only setup-state promotion window
	// and leaves both players permanently classified as waiting spectators.
	if ( !gameLocal.isClient ) {
		UpdateQueue();

		const bool arena = gameLocal.mpGame.ArenaIntermissionMP( );
		if ( currentState == GAMEREVIEW && jkx::DuelRotationDue( rotateAfter, gameLocal.time ) ) {
			rotateAfter = 0;
			PublishWinnerMP( NULL );
			if ( PowerDuel( ) ) {
				RotatePowerLosers( );
				AddPowerDuelPlayers( );
			} else {
				RotateLoser( );
				PromoteFromQueue( );
			}
		} else if ( PowerDuel( ) ) {
			if ( currentState != GAMEREVIEW ) {
				AddPowerDuelPlayers( );
			}
		} else if ( currentState == WARMUP || currentState == INACTIVE || currentState == NEXTGAME ) {
			PromoteFromQueue();
			// AddTournamentPlayer never displaces a seated bot. Keep Q4's
			// promotion when server rules require a human to leave warmup.
			if ( !arena || !gameLocal.serverInfo.GetBool( "si_allowNoHumans" ) ) {
				PreferHumanContenders( );
			}
		} else if ( currentState == GAMEON && arena &&
					jkx::FillLiveDuelMP( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP, fragLimitTimeout != 0,
										 contenders[ 0 ] >= 0 || contenders[ 1 ] >= 0 ) ) {
			// CheckTournament fills vacant seats even after a solo start without warmup.
			// Never replace a live contestant, including a bot, to admit a challenger.
			PromoteFromQueue( );
		}
	}

	rvDMGameState::Run();

	if ( gameLocal.isServer && gameLocal.mpGame.ArenaIntermissionMP( ) ) {
		PublishHealthJK3MP( );
	}
	if ( gameLocal.isClient || ( currentState == GAMEREVIEW && gameLocal.mpGame.ArenaIntermissionMP( ) ) ) {
		return;
	}

	// hold everyone who is not a contender in spectator
	for ( i = 0; i < gameLocal.numClients; i++ ) {
		idEntity *ent = gameLocal.entities[ i ];

		if ( !ent || !ent->IsType( idPlayer::GetClassType() ) ) {
			continue;
		}

		idPlayer *p = static_cast< idPlayer * >( ent );
		if ( p->wantSpectate ) {
			continue;
		}

		bool isContender = IsContender( i );

		if ( !isContender && !p->spectating ) {
			p->ServerSpectate( true );
		}
	}
}

/*
================
rvDuelGameState::IsType
================
*/
bool rvDuelGameState::IsType( gameStateType_t t ) const {
	return ( t == rvDuelGameState::type );
}

/*
================
rvDuelGameState::GetClassType
================
*/
gameStateType_t rvDuelGameState::GetClassType( void ) {
	return rvDuelGameState::type;
}
