// Copyright (C) 2026 JKX
#include "Summary.h"
#include "../../hud/CampaignClock.h"

static idCVar cg_drawScores( "cg_drawScores", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
							 "Show Classic team scores in the upper right" );

static float DrawElapsedMP( const idUserInterface &hud, float top ) {
	const jkx::campaignClock_t clock( hud.GetStateInt( "oq4_elapsed" ) );
	const idStr				   text = va( "%d:%02d", clock.minutes, clock.seconds );
	if ( MatchAcademyMP( ) ) {
		const idVec2 size = jkxClassicMatchHud::FontMetrics( text );
		jkxClassicMatchHud::FontLine( text, 635 - size.x, top + 2, colorWhite );
		return jkx::TimerBottomMP( top, size.y );
	}
	// Outcast CG_DrawBigString uses a fixed 16 by 16 glyph with a black shadow.
	const float size = TextScaleMP( 16 );
	const float left = 635 - text.Length( ) * size;
	TeamTextMP( text, left + 2, top + 4, text.Length( ), size, size, colorBlack );
	TeamTextMP( text, left, top + 2, text.Length( ), size, size, colorWhite );
	return jkx::TimerBottomMP( top, size );
}

static float DrawTeamSummaryMP( float top ) {
	if ( !jkx::TeamSummaryMP( cg_drawScores.GetBool( ), gameLocal.IsTeamGame( ), jkx::SiegeJK3MP( ) ) ) {
		return top;
	}
	const idStr red	 = MatchLabelMP( "RED", "#str_981139" );
	const idStr blue = MatchLabelMP( "BLUE", "#str_981140" );
	const idStr row = va( "%s: %d %s: %d", red.c_str( ), gameLocal.mpGame.GetScoreForTeam( TEAM_MARINE ), blue.c_str( ),
						  gameLocal.mpGame.GetScoreForTeam( TEAM_STROGG ) );
	jkxClassicMatchHud::Text( row, 630, top, 300, colorWhite, .7f * 20 / 15, true, false, false, true, true );
	return top + TextScaleMP( 15 );
}

// CalculateRanks publishes sortedClients[0] as CS_CLIENT_DUELWINNER
// outside tournament play. Q4 already supplies this sorted list.
static bool DrawLeaderSummaryMP( const idPlayer &view, float &bottom ) {
	if ( gameLocal.gameType != GAME_DM || jkx::JediMasterMP( ) || view.spawnArgs.GetInt( "privateDuelOpponent" ) ) {
		return false;
	}
	idPlayer *leader = gameLocal.mpGame.GetRankedPlayer( 0 );
	if ( !leader || !leader->GetUserInfo( ) || leader->GetInstance( ) != view.GetInstance( ) ) {
		return false;
	}
	const bool		  academy = MatchAcademyMP( );
	const idMaterial *icon	  = MatchPortraitMP( *leader );
	if ( !jkx::LeaderSummaryMP( academy, icon != NULL, cg_drawEnemyInfo.GetBool( ), view.spectating, view.health ) ) {
		return false;
	}
	const idStr title = va( "%s: %d", MatchLabelMP( "LEADER", academy ? "#str_91205197" : "#str_90000624" ),
							gameLocal.mpGame.GetRankedPlayerScore( 0 ) );
	bottom += 5;
	MatchIconMP( icon, 575, bottom, 60 );
	bottom += 60;
	const float step = TextScaleMP( 15 );
	jkxClassicMatchHud::Text( leader->GetUserInfo( )->GetString( "ui_name" ), 630, bottom + step * .5f, 180, colorWhite,
							  1, true );
	jkxClassicMatchHud::Text( title, 630, bottom + step * 1.5f, 180, colorWhite, 1, true );
	bottom += 2 * step + 3;
	return true;
}
