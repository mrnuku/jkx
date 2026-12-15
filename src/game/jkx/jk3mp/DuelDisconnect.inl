// Included by MultiplayerGame.cpp. The player destructor also runs during map teardown.
namespace jkx {
static void DuelDisconnectJK3MP( rvDuelGameState &duel, int leaving ) {
	const mpGameState_t phase = duel.GetMPGameState( );
	if ( ( phase != GAMEON && phase != SUDDENDEATH ) || !duel.IsContender( leaving ) ) {
		return;
	}
	const int slot = duel.GetContender( duel.GetContender( 0 ) == leaving ? 1 : 0 );
	if ( slot < 0 || !gameLocal.mpGame.IsInGame( slot ) ) {
		return;
	}
	idPlayer *opponent = gameLocal.GetClientByNum( slot );
	if ( !opponent || opponent->wantSpectate || opponent->spectating ) {
		return;
	}
	// Academy ClientDisconnect awards the remaining contestant regardless of rank.
	gameLocal.mpGame.SetPlayerScore( opponent, 0 );
	gameLocal.mpGame.AddPlayerWin( opponent, 1 );
}
}
