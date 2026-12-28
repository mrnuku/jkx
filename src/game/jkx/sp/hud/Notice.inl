// Copyright (C) 2026 JKX
#include "Notice.h"

// OpenJK added left alignment as an Outcast option. The default retains
// Raven's small-font measurement and medium-font draw in both campaigns.
static idCVar cg_missionInfoCentered( "cg_missionInfoCentered", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
									  "Center Outcast datapad update text" );

static void MissionLineSP( const char *key, int y, bool centered ) {
	const char *text = common->GetLocalizedString( key );
	const float x	 = centered ? 320 - int( jkxClassicMatchHud::FontMetrics( text, true ).x ) / 2 : 0;
	jkxClassicMatchHud::FontLine( text, x, y, idVec4( .953f, .378f, .250f, 1 ) );
}

static void DrawObjectiveNoticeSP( const idPlayer &player ) {
	if ( player.health <= 0 || !player.spawnArgs.GetBool( "pending_objective_notice" ) ) {
		return;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	const bool academy	= gameLocal.CampaignTitle( ) == jkx::GAME_JK3;
	const bool centered = academy || cg_missionInfoCentered.GetBool( );
	const bool power	= player.spawnArgs.FindKey( "datapad_power_update" ) != NULL;
	if ( !academy ) {
		MissionLineSP( "#str_981129", 320, centered );
		if ( power ) {
			MissionLineSP( "#str_981131", 345, centered );
		}
	}
	if ( academy || player.spawnArgs.GetBool( "datapad_objective_update" ) ) {
		MissionLineSP( "#str_981130", jkx::ObjectiveNoticeY( academy, power ), centered );
	}
	renderSystem->SetUseUIViewportFor2D( viewport );
}
