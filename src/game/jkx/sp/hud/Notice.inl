// Copyright (C) 2026 JKX
#include "Notice.h"

// OpenJK added left alignment as an Outcast option. The default retains
// Raven's small-font measurement and medium-font draw in both campaigns.
static idCVar cg_missionInfoCentered( "cg_missionInfoCentered", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
									  "Center Outcast datapad update text" );

static void MissionLineSP( idUserInterface &status, const char *line, const char *key, int y, bool centered ) {
	if ( !key ) {
		status.SetStateString( line, "" );
		return;
	}
	const char *text = common->GetLocalizedString( key );
	const float x	 = centered ? 320 - int( jkxClassicMatchHud::FontMetrics( text, true ).x ) / 2 : 0;
	status.SetStateString( line, text );
	status.SetStateFloat( va( "%sLeft", line ), x / SCREEN_WIDTH );
	status.SetStateInt( va( "%sTop", line ), y );
}

static void DrawObjectiveNoticeSP( const idPlayer &player ) {
	if ( player.health <= 0 || !player.spawnArgs.GetBool( "pending_objective_notice" ) ) {
		return;
	}
	idUserInterface *status = jkx::StatusDocument( jkx::STATUS_CAMPAIGN );
	if ( !status ) {
		return;
	}
	const bool academy	= gameLocal.CampaignTitle( ) == jkx::GAME_JK3;
	const bool centered = academy || cg_missionInfoCentered.GetBool( );
	const bool power	= player.spawnArgs.FindKey( "datapad_power_update" ) != NULL;
	const bool objective = academy || player.spawnArgs.GetBool( "datapad_objective_update" );
	MissionLineSP( *status, "datapad", academy ? NULL : "#str_981129", 320, centered );
	MissionLineSP( *status, "power", !academy && power ? "#str_981131" : NULL, 345, centered );
	MissionLineSP( *status, "objective", objective ? "#str_981130" : NULL, jkx::ObjectiveNoticeY( academy, power ),
				   centered );
	PaintCampaignStatus( status, "notice" );
}
