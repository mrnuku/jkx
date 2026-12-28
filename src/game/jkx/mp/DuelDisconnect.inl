// Copyright (C) 2026 JKX
// Included by MultiplayerGame.cpp. The player destructor also runs during map teardown.
#include "DuelResult.h"

namespace jkx {
static void DuelDisconnectJK3MP( rvDuelGameState &duel, int leaving ) {
	const mpGameState_t phase = duel.GetMPGameState( );
	if ( ( phase != GAMEON && phase != SUDDENDEATH ) || !duel.IsContender( leaving ) ) {
		return;
	}
	const int slot = duel.GetContender( duel.GetContender( 0 ) == leaving ? 1 : 0 );
	if ( slot < 0 || slot >= MAX_CLIENTS || !gameLocal.mpGame.IsInGame( slot ) ||
		 !DuelDisconnectWinMP( gameLocal.GameVariant( ), leaving, slot, gameLocal.mpGame.GetScore( leaving ),
							   gameLocal.mpGame.GetScore( slot ) ) ) {
		return;
	}
	idPlayer *opponent = gameLocal.GetClientByNum( slot );
	if ( !opponent || opponent->wantSpectate || opponent->spectating ) {
		return;
	}
	if ( gameLocal.GameVariant( ) == gameVariant_t::JK3MP ) {
		gameLocal.mpGame.SetPlayerScore( opponent, 0 );
	}
	gameLocal.mpGame.AddPlayerWin( opponent, 1 );
	// A vacancy can fill during live play. Only the deciding win survives
	// into review without a fresh two-player AdjustTournamentScores call.
	if ( DuelWinLimitReached( gameLocal.mpGame.GetWins( slot ), cvarSystem->GetCVarInteger( "duel_fraglimit" ) ) ) {
		duel.PublishWinnerMP( opponent );
	}
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_DUEL_DISCONNECT leaving=%d winner=%d wins=%d score=%d\n", leaving, slot,
						  gameLocal.mpGame.GetWins( slot ), gameLocal.mpGame.GetScore( slot ) );
	}
}
}
