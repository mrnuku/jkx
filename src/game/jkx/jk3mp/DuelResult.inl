// Copyright (C) 2026 JKX
// Duel results settle at review, except for Academy's immediate Power Duel death awards.
#include "DuelResult.h"
#include "../mp/ArenaTeam.h"
#include "../mp/Player.h"

namespace jkx {
// The Academy release initializes modificationCount, not trackChange,
// in this short table row. Only OpenJK broadcasts changes to this switch.
static idCVar d_powerDuelPrint( "d_powerDuelPrint", "0", CVAR_GAME | CVAR_INTEGER | CVAR_NOCHEAT,
								"Print Academy arena win condition diagnostics on the server" );

static idCVar duel_fraglimit( "duel_fraglimit", "10",
							  CVAR_GAME | CVAR_INTEGER | CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_NORESET,
							  "Duel wins before changing maps (zero disables the limit)", 0, MP_PLAYER_MAXWINS );

static idCVar si_powerDuel( "si_powerDuel", "0", CVAR_GAME | CVAR_BOOL | CVAR_SERVERINFO,
							"Academy casual Duel with one player against two" );
static idCVar g_powerDuelStartHealth( "g_powerDuelStartHealth", "150", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE,
									  "Lone duelist initial health", 1, 999 );
static idCVar g_powerDuelEndHealth( "g_powerDuelEndHealth", "90", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE,
									"Lone duelist final health", 1, 999 );

int DuelSpawnHealth( int slot ) {
	if ( !rvDuelGameState::PowerDuel( ) ) {
		return 100;
	}
	const rvDuelGameState *duel = static_cast<const rvDuelGameState *>( gameLocal.mpGame.GetGameState( ) );
	return PowerDuelHealth( duel && duel->GetContender( 0 ) == slot ? duelTeam_t::LONE : duelTeam_t::DOUBLE,
							gameLocal.mpGame.GetWins( slot ), duel_fraglimit.GetInteger( ),
							g_powerDuelStartHealth.GetInteger( ), g_powerDuelEndHealth.GetInteger( ) );
}

static bool CasualDuelMP( ) {
	return gameLocal.gameType == GAME_DUEL && gameLocal.mpGame.ArenaIntermissionMP( );
}

static bool DuelLimitHit( bool activeOnly = false ) {
	const int limit = duel_fraglimit.GetInteger( );
	for ( int i = 0; i < gameLocal.numClients; i++ ) {
		// CheckExitRules checks TEAM_FREE. Intermission instead examines
		// every connected record, including the player just rotated out.
		idPlayer *player = gameLocal.GetClientByNum( i );
		if ( player && gameLocal.mpGame.IsInGame( i ) &&
			 ( !activeOnly || gameLocal.mpGame.IsRankedParticipant( player ) ) &&
			 DuelWinLimitReached( gameLocal.mpGame.GetWins( i ), limit ) ) {
			return true;
		}
	}
	return false;
}

static void DuelResetWinsLosses( ) {
	for ( int i = 0; i < gameLocal.numClients; i++ ) {
		idPlayer *player = gameLocal.GetClientByNum( i );
		if ( player && gameLocal.mpGame.IsInGame( i ) && player->IsType( jkxMultiplayerPlayer::Type ) ) {
			gameLocal.mpGame.SetPlayerWin( player, 0 );
			static_cast<jkxMultiplayerPlayer *>( player )->duelLosses = 0;
		}
	}
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_DUEL_RESET limit=%d\n", duel_fraglimit.GetInteger( ) );
	}
}
}

void rvDuelGameState::ChangeDuelTeam( idPlayer *player, jkx::duelTeam_t requested ) {
	if ( !gameLocal.isServer || !PowerDuel( ) || !player || !player->IsType( jkxMultiplayerPlayer::Type ) ||
		 currentState == GAMEREVIEW || currentState == NEXTGAME ) {
		return;
	}
	const int slot = player->entityNumber;
	if ( slot < 0 || slot >= MAX_CLIENTS || gameLocal.entities[ slot ] != player ||
		 !gameLocal.mpGame.IsInGame( slot ) ||
		 !jkx::CanChangeDuelTeam( duelTeam[ slot ], requested, gameLocal.time, switchDuelTeamTime[ slot ] ) ) {
		return;
	}
	if ( player->wantSpectate && !IsContender( slot ) &&
		 jkx::PowerDuelEntryJK3MP( requested, player->forceScoreBoard && !player->forceScoreBoardTime,
								   player->spawnArgs.GetInt( "followRank" ) ) ) {
		// Power Duel has no normal team command. The explicit role request
		// sets play intent, still subject to the native spectator lock.
		gameLocal.mpGame.RequestTeamMP( player, int( jkx::teamRequestMP_t::AUTO ), true );
		if ( player->wantSpectate ) {
			return;
		}
	}
	if ( IsContender( slot ) ) {
		if ( currentState == GAMEON ) {
			const int seat = contenders[ 0 ] == slot ? 0 : ( contenders[ 1 ] == slot ? 1 : 2 );
			if ( !eliminated[ seat ] ) {
				// Do not change the role of a newly promoted player while their
				// first spawn is pending. The assigned seat still owns the role.
				if ( player->spectating || player->health <= 0 || PowerDuelOver( ) ) {
					return;
				}
				// player_die evaluates the old team before Cmd_DuelTeam_f changes it.
				player->Kill( false, false );
				if ( player->health > 0 || !eliminated[ seat ] ) {
					return;
				}
			}
		} else {
			for ( int i = 0; i < 3; i++ ) {
				if ( contenders[ i ] == slot ) {
					contenders[ i ] = -1;
					eliminated[ i ] = false;
				}
			}
			player->ServerSpectate( true );
		}
	}
	duelTeam[ slot ]		   = requested;
	// OpenJK enables the five-second debounce left inactive in Raven Cmd_DuelTeam_f.
	// Only a completed role change starts the clock. A rejected request must not extend it.
	switchDuelTeamTime[ slot ] = gameLocal.time + 5000;
	gameLocal.mpGame.SetPlayerWin( player, 0 );
	static_cast<jkxMultiplayerPlayer *>( player )->duelLosses = 0;
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_DUEL_TEAM slot=%d role=%d time=%d\n", slot, int( requested ), gameLocal.time );
	}
}

void rvDuelGameState::AdjustTournamentScoresJK3( ) {
	if ( PowerDuel( ) ) {
		if ( !PowerDuelOver( ) ) {
			// RemovePowerDuelLosers falls back to sortedClients[0] only when
			// nobody died. SortRanks puts the active lone player first.
			if ( !eliminated[ 1 ] && !eliminated[ 2 ] && gameLocal.mpGame.TimeLimitHit( ) ) {
				roundLoser = contenders[ 0 ];
			}
			return;
		}
		const bool loneWon = !eliminated[ 0 ];
		for ( int i = 0; i < 3; i++ ) {
			const int slot	 = contenders[ i ];
			idPlayer *player = slot >= 0 ? gameLocal.GetClientByNum( slot ) : NULL;
			if ( !player || !player->IsType( jkxMultiplayerPlayer::Type ) || !gameLocal.mpGame.IsInGame( slot ) ||
				 duelTeam[ slot ] != ( i == 0 ? jkx::duelTeam_t::LONE : jkx::duelTeam_t::DOUBLE ) ) {
				continue;
			}
			const int result = jkx::PowerDuelResultJK3MP( ( i == 0 ) == loneWon, eliminated[ i ],
														  player->spectating || player->wantSpectate, player->health );
			jkxMultiplayerPlayer *duelist = static_cast<jkxMultiplayerPlayer *>( player );
			if ( result > 0 ) {
				gameLocal.mpGame.AddPlayerWin( player, 1 );
			} else if ( result < 0 ) {
				duelist->duelLosses = Min( duelist->duelLosses + 1, MP_PLAYER_MAXWINS );
			}
			if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
				gameLocal.Printf( "JKX_POWER_RESULT slot=%d loneWon=%d eliminated=%d wins=%d losses=%d\n", slot,
								  int( loneWon ), int( eliminated[ i ] ), gameLocal.mpGame.GetWins( slot ),
								  duelist->duelLosses );
			}
		}
		return;
	}
	// A live disconnect can already have awarded the deciding win.
	if ( jkx::DuelLimitHit( true ) ) {
		return;
	}
	PublishWinnerMP( NULL );
	const mpMatchTransitionReason_t reason = gameLocal.mpGame.GetMatchSession( ).GetLastTransition( ).reason;
	if ( reason != MP_MATCH_TRANSITION_LIMIT_REACHED && reason != MP_MATCH_TRANSITION_FORFEIT ) {
		return;
	}
	jkxMultiplayerPlayer *players[ 2 ];
	for ( int i = 0; i < 2; i++ ) {
		const int slot = contenders[ i ];
		if ( slot < 0 || slot >= MAX_CLIENTS || !gameLocal.mpGame.IsInGame( slot ) || !gameLocal.entities[ slot ] ||
			 !gameLocal.entities[ slot ]->IsType( jkxMultiplayerPlayer::Type ) ) {
			return;
		}
		players[ i ] = static_cast<jkxMultiplayerPlayer *>( gameLocal.entities[ slot ] );
	}
	if ( reason == MP_MATCH_TRANSITION_FORFEIT && forfeitingContender < 0 ) {
		return;
	}
	// A last frag during the queued transition can still tie Outcast's
	// scores. Only Academy compares vitality before falling back to rank.
	const bool academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const int  first   = academy ? players[ 0 ]->health + players[ 0 ]->inventory.armor : 0;
	const int  second  = academy ? players[ 1 ]->health + players[ 1 ]->inventory.armor : 0;
	roundLoser = jkx::DuelLoserJK3MP( contenders[ 0 ], contenders[ 1 ], gameLocal.mpGame.GetScore( players[ 0 ] ),
									  gameLocal.mpGame.GetScore( players[ 1 ] ), first, second, forfeitingContender );
	if ( roundLoser < 0 ) {
		return;
	}
	const int			  seat	 = roundLoser == contenders[ 0 ] ? 0 : 1;
	jkxMultiplayerPlayer *winner = players[ 1 - seat ];
	jkxMultiplayerPlayer *loser	 = players[ seat ];
	gameLocal.mpGame.AddPlayerWin( winner, 1 );
	PublishWinnerMP( winner );
	loser->duelLosses = Min( loser->duelLosses + 1, MP_PLAYER_MAXWINS );
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_DUEL_RESULT winner=%d loser=%d wins=%d losses=%d vitality=%d/%d forfeit=%d\n",
						  winner->entityNumber, roundLoser, gameLocal.mpGame.GetWins( winner ), loser->duelLosses,
						  first, second, forfeitingContender );
	}
}
