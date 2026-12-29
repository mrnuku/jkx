// Copyright (C) 2026 JKX
#include "Credits.h"
#include "script/ObjectiveState.h"

static idCVar cg_endcredits( "cg_endcredits", "0", CVAR_GAME | CVAR_BOOL, "Run campaign closing credits" );

static void UpdateCredits( ) {
	idDict &state = gameLocal.world->spawnArgs;
	// CG_DrawCredits restores the ordinary clock when the last cutscene
	// was fast-forwarded. A skipped game frame need not have a draw pass.
	if ( cg_endcredits.GetBool( ) && gameLocal.skipCinematic ) {
		StopCampaignSkip( );
	}
	if ( !state.GetBool( "creditsFinished" ) || gameLocal.sessionCommand.Length( ) ) {
		return;
	}
	if ( gameLocal.GetCamera( ) ) {
		gameLocal.SetCamera( NULL );
	}
	// The session suspends game tics during a movie. Its next tic handles
	// completion and deliberate skips alike, without issuing a second RoQ.
	if ( jkx::PlayClosingMovie( gameLocal.CampaignTitle( ) == jkx::GAME_JK3, state.GetBool( "creditsMovie" ) ) ) {
		state.SetBool( "creditsMovie", true );
		gameLocal.sessionCommand = "jkxVideo outcast 0 0";
		return;
	}
	state.Delete( "creditsFinished" );
	state.Delete( "creditsMovie" );
	gameLocal.sessionCommand = "disconnect";
}

static void CreditText( idUserInterface &gui, int &line, const char *text, int side, float y ) {
	if ( !text || !*text )
		return;
	gui.SetStateString( va( "line%d", line ), text );
	gui.SetStateInt( va( "side%d", line ), side );
	gui.SetStateFloat( va( "top%d", line ), y );
	++line;
}

static void DrawCredits( idPlayer &player ) {
	const jkx::gameTitle_t title = gameLocal.CampaignTitle( );
	if ( title == jkx::TITLE_UNSET || !gameLocal.world ) {
		return;
	}
	idDict &state = gameLocal.world->spawnArgs;
	int		start = state.GetInt( "creditsStart", "-1" );
	if ( start < 0 && !cg_endcredits.GetBool( ) ) {
		return;
	}
	const bool	  academy = title == jkx::GAME_JK3;
	const idDict *credits = gameLocal.FindEntityDefDict( academy ? "jk3_credits" : "jk2_credits", false );
	idUserInterface *gui	 = jkx::StatusDocument( jkx::STATUS_CREDITS );
	if ( !credits || !gui ) {
		gameLocal.Warning( "Missing campaign credits. Refresh Classic HUD assets." );
		cg_endcredits.SetBool( false );
		state.Delete( "creditsStart" );
		return;
	}
	if ( start < 0 ) {
		start = gameLocal.time;
		state.SetInt( "creditsStart", start );
		// Academy selects the alternate ending only for a failed LIGHTSIDE_OBJ.
		if ( academy ) {
			const bool			 dark = ( player.spawnArgs.GetInt( "obj_LIGHTSIDE_OBJ" ) & jkx::OBJECTIVE_FAILED ) != 0;
			const idSoundShader *music =
				declManager->FindSound( dark ? "sound/jk3/credits_dark" : "sound/jk3/credits_light", false );
			if ( music ) {
				gameLocal.world->StartSoundShader( music, SND_CHANNEL_AMBIENT,
												   SSF_GLOBAL | SSF_MUSIC | SSF_NO_OCCLUSION | SSF_NO_RANDOMSTART,
												   false, NULL );
			}
		}
	}
	cg_endcredits.SetBool( false );
	const int  elapsed	= Max( 0, gameLocal.time - start );
	const int  card		= elapsed / 4000;
	const int  cards	= credits->GetInt( "cards" );
	const float size	 = jkxClassicMatchHud::FontMetrics( "M" ).y;
	// Two columns and at most 48 visible rows at the minimum HUD scale.
	const int height = Max( 11, int( 1.5f * size ) );
	int		  line	 = 0;
	gui->SetStateFloat( "size", size );
	gui->SetStateFloat( "alpha", card < cards ? jkx::CreditAlpha( elapsed % 4000 ) : 1.f );
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	if ( card < cards ) {
		const int	count = credits->GetInt( va( "count%d", card ) );

		const int	top	  = ( 480 - ( count + 2 ) * height ) / 2;
		CreditText( *gui, line, credits->GetString( va( "card%d", card ) ), 0, top );
		for ( int i = 0; i < count; ++i ) {
			CreditText( *gui, line, credits->GetString( va( "card%d_%d", card, i ) ), 0, top + ( i + 2 ) * height );
		}
	} else {
		// CG_Credits_Draw gives each line fifteen seconds to cross the screen.
		const int top  = 480 - jkx::CreditScroll( elapsed - cards * 4000 );
		const int rows = credits->GetInt( "rows" );
		for ( int i = Max( 0, -top / height ); i < rows && top + i * height < 480; ++i ) {
			const int y = top + i * height;
			CreditText( *gui, line, credits->GetString( va( "row%d", i ) ), 0, y );
			CreditText( *gui, line, credits->GetString( va( "left%d", i ) ), -1, y );
			CreditText( *gui, line, credits->GetString( va( "right%d", i ) ), 1, y );
		}
		if ( top + rows * height < 0 ) {
			state.Delete( "creditsStart" );
			state.SetBool( "creditsFinished", true );
		}
	}
	gui->SetStateInt( "lines", line );
	gui->StateChanged( gameLocal.time );
	gui->Redraw( gameLocal.time );
	renderSystem->SetUseUIViewportFor2D( viewport );
}
