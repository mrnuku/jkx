// Copyright (C) 2026 JKX
#include "Summary.h"
#include "../../hud/CampaignClock.h"

static idCVar cg_drawScores( "cg_drawScores", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
							 "Show Classic team scores in the upper right" );

static float DrawElapsedMP( const idUserInterface &hud, float top ) {
	const jkx::campaignClock_t clock( hud.GetStateInt( "oq4_elapsed" ) );
	const idStr				   text = va( "%d:%02d", clock.minutes, clock.seconds );
	const bool				   academy = MatchAcademyMP( );
	const float				   size	   = academy ? jkxClassicMatchHud::FontMetrics( text ).y : TextScaleMP( 16 );
	if ( idUserInterface *doc = TeamDocumentMP( "timer", top + 2 ) ) {
		doc->SetStateFloat( "clockSize", size );
		if ( academy ) {
			doc->SetStateString( "elapsed", text );
		} else {
			// Outcast CG_DrawBigString advances one full 16 by 16 cell even
			// for the colon. Milliseconds fit at most five minute digits.
			for ( int i = 0; i < 8; ++i ) {
				const int at = text.Length( ) - 1 - i;
				doc->SetStateString( va( "clock%d", i ), at >= 0 ? text.Mid( at, 1 ).c_str( ) : "" );
			}
		}
		PresentMatchMP( *doc );
	}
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
	if ( idUserInterface *doc = TeamDocumentMP( "summary", top ) ) {
		MatchNameMP( *doc, "points", row, 20, 300, 16, .7f );
		PresentMatchMP( *doc );
	}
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
	if ( idUserInterface *doc =
			 MatchOpponentMP( icon, bottom, leader->GetUserInfo( )->GetString( "ui_name" ), title, false, true ) )
		PresentMatchMP( *doc );
	bottom += 60 + 2 * TextScaleMP( 15 ) + 3;
	return true;
}
