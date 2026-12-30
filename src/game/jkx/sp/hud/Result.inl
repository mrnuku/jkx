// Copyright (C) 2026 JKX
#include "Result.h"
#include "../../hud/MenuCursor.h"

namespace jkx {
static void FailureLineJK2( idUserInterface &panels, const char *name, const failureLineJK2_t &line ) {
	panels.SetStateFloat( va( "%sY", name ), line.y );
	panels.SetStateFloat( va( "%sSize", name ), line.scale * ( line.smallFont ? 18.f : 20.f ) );
}

static void FailureMenuJK3( idUserInterface &panels, const idDict &state ) {
	const bool select  = state.GetBool( "missionFailedSelect" );
	const int  count   = FailureRowsJK3( select );
	const int  focus   = state.GetBool( "selection_pointer" )
							 ? FailureHitJK3( state.GetInt( "selection_x" ), state.GetInt( "selection_y" ), select )
							 : state.GetInt( "missionFailedChoice" );
	const bool focused = focus >= 0 && focus < count;
	panels.SetStateInt( "choice", focused ? focus : -1 );
	panels.SetStateInt( "rows", count );
	panels.SetStateString( "glow", "q4-decl/jk3/hud/player/menu_buttonback" );

	// Item_TextColor pulses every component between full and 80% focus.
	panels.SetStateFloat( "pulse", .9f - .1f * idMath::Sin( float( gameLocal.realClientTime / 75 ) ) );
	for ( int i = 0; i < count; ++i ) {
		panels.SetStateInt( va( "row%dY", i ), FailureRowYJK3( i ) );
	}
	panels.SetStateString( "caption", focused ? common->GetLocalizedString( va( "#str_%d", 91001019 + focus ) ) : "" );
}

static void DrawMissionFailureSP( const idPlayer &player ) {
	const bool academy = gameLocal.CampaignTitle( ) == GAME_JK3;
	// A loss during a camera sequence may not yet open Academy's failure
	// menu. Retry on later frames instead of consuming the reason early.
	if ( !ShowResultSP( gameLocal.time, player.spawnArgs.GetInt( "missionStatusDeadTime" ), player.health <= 0,
						player.spawnArgs.GetBool( "missionStatusShow" ), gameLocal.IsPresentationMenuPaused( ),
						academy && ( gameLocal.inCinematic || gameLocal.GetCamera( ) ||
									 player.spawnArgs.GetBool( "missionFailedRetry" ) ) ) ) {
		return;
	}
	const char *reason = player.spawnArgs.GetString( "mission_status_reason" );
	if ( !*reason ) {
		reason = academy ? "#str_91130401" : "#str_90067101";
	}
	idUserInterface *panels = FailurePanels( );
	if ( !panels ) {
		return;
	}
	panels->SetStateBool( "academy", academy );
	panels->SetStateString( "reason", common->GetLocalizedString( reason ) );
	if ( academy ) {
		FailureMenuJK3( *panels, player.spawnArgs );
	} else {
		FailureLineJK2( *panels, "heading", failureHeadingJK2 );
		FailureLineJK2( *panels, "reason", failureReasonJK2 );
		FailureLineJK2( *panels, "reload", failureReloadJK2 );
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( true );
	panels->StateChanged( gameLocal.realClientTime );
	panels->Redraw( gameLocal.realClientTime );
	if ( academy && player.spawnArgs.GetBool( "selection_pointer" ) ) {
		DrawMenuCursor( true, false, player.spawnArgs.GetInt( "selection_x" ), player.spawnArgs.GetInt( "selection_y" ),
						true );
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
}
} // namespace jkx
