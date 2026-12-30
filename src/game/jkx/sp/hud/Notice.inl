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

static bool HasObjectiveNoticeSP( const idPlayer &player ) {
	return player.health > 0 && player.objectiveSystem && player.spawnArgs.GetBool( "pending_objective_notice" ) &&
		   !player.spawnArgs.GetBool( "missionStatusShow" );
}

float jkxClassicHud::CaptionBottomSP( const idPlayer &player, float bottom ) {
	if ( !g_showHud.GetBool( ) || gameLocal.inCinematic || player.objectiveSystemOpen ) {
		return bottom;
	}
	const bool	notice = gameLocal.CampaignTitle( ) == jkx::GAME_JK2 && HasObjectiveNoticeSP( player );
	const float scale =
		HideStatus( player ) ? 0.f : idMath::ClampFloat( .5f, 2.f, cvarSystem->GetCVarFloat( "ui_hudScale" ) );
	return jkx::CampaignCaptionBottom( bottom, notice, scale );
}

static void DrawObjectiveNoticeSP( const idPlayer &player ) {
	if ( !HasObjectiveNoticeSP( player ) ) {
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
	MissionLineSP( *status, "datapad", academy ? NULL : "#str_981129", jkx::DATAPAD_NOTICE_Y, centered );
	MissionLineSP( *status, "power", !academy && power ? "#str_981131" : NULL, 345, centered );
	MissionLineSP( *status, "objective", objective ? "#str_981130" : NULL, jkx::ObjectiveNoticeY( academy, power ),
				   centered );
	PaintCampaignStatus( status, "notice" );
}
