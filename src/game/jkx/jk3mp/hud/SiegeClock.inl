#include "SiegeClock.h"

static bool DrawSiegeClockJK3MP( const idPlayer &viewer, float top ) {
	if ( !jkx::SiegeJK3MP( ) || !gameLocal.mpGame.GetGameState( ) ||
		 gameLocal.mpGame.GetGameState( )->GetMPGameState( ) != GAMEON ) {
		return false;
	}
	// CG_DrawSiegeDeathTimer paints the same frame and covers the round
	// clock. Resolve that precedence before submitting the HUD primitives.
	const int wave = gameLocal.mpGame.SiegeReinforcementJK3MP( viewer );
	const int seconds =
		jkx::SiegeClockSecondsJK3MP( gameLocal.mpGame.SiegeElapsedJK3MP( ), gameLocal.mpGame.GetMatchLengthMsec( ),
									 gameLocal.serverInfo.GetBool( "g_siegeTeamSwitch", "1" ),
									 cvarSystem->GetCVarInteger( "g_siegeTimeOverride" ), wave );
	if ( seconds < 0 ) {
		return false;
	}
	idVec4 color( 0, .6f, 0, 1 );
	if ( wave < 0 ) {
		const idDict *map = MultiplayerResolveMapDecl( gameLocal.serverInfo.GetString( "si_map" ) );
		// The presentation checks team one first, unlike InitSiegeMode.
		const int		timed		= map->GetInt( "siege1_timed" ) ? TEAM_MARINE : TEAM_STROGG;
		const idPlayer *member		= viewer.spectating ? MatchPlayerMP( viewer.spectator ) : &viewer;
		const bool		timedViewer = member && !member->spectating && member->team == timed;
		color						= timedViewer ? idVec4( .835f, .015f, .015f, 1 ) : idVec4( 0, .613f, .097f, 1 );
	}
	const idMaterial *frame = declManager->FindMaterial( "jk3/hud/count", false );
	if ( frame ) {
		renderSystem->SetColor( colorWhite );
		renderSystem->DrawStretchPic( 560, top, 80, 40, 0, 0, 1, 1, frame );
	}
	jkxClassicMatchHud::Text( va( "%d:%02d", seconds / 60, seconds % 60 ), 575, top + 16, 64, color, 1.2f, false, true,
							  true );
	return true;
}
