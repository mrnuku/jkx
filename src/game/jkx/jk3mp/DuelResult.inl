// Copyright (C) 2026 JKX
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
