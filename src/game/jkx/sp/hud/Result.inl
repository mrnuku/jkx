#include "Result.h"

namespace jkx {
static void DrawFailureLineJK2( const char *text, const failureLineJK2_t &line ) {
	const idVec4 ink = line.smallFont ? idVec4( 0, 1, 1, 1 ) : idVec4( .835f, .015f, .015f, 1 );
	jkxClassicMatchHud::Proportional( common->GetLocalizedString( text ), 320, line.y, 640, ink, line.scale, true,
									  line.smallFont );
}

static void FailurePictureJK3( float x, float y, float width, float height, const char *path, const idVec4 &ink ) {
	const idMaterial *image = declManager->FindMaterial( path, false );
	if ( !image ) {
		return;
	}
	// Match the mission selector's virtual canvas, including its cursor.
	const float ratio =
		( 640.f * Max( 1, renderSystem->GetScreenHeight( ) ) ) / ( 480.f * Max( 1, renderSystem->GetScreenWidth( ) ) );
	const float sx = Min( 1.f, ratio );
	const float sy = Min( 1.f, 1.f / ratio );
	renderSystem->SetColor( ink );
	renderSystem->DrawStretchPic( 320 + ( x - 320 ) * sx, 240 + ( y - 240 ) * sy, width * sx, height * sy, 0, 0, 1, 1,
								  image );
}

static void DrawFailureMenuJK3( const idDict &state, const char *reason ) {
	const idVec4 panel( .015f, .015f, .229f, .5f );
	const idVec4 gold( 1, .682f, 0, 1 );
	FailurePictureJK3( 50, 10, 540, 80, "_white", panel );
	FailurePictureJK3( 170, 380, 300, 95, "_white", panel );
	jkxClassicMatchHud::CenterMenuLine( common->GetLocalizedString( "#str_91130400" ), 19, 640, 40, colorRed, 3, 1 );
	jkxClassicMatchHud::CenterMenuLine( common->GetLocalizedString( reason ), 59, 640, 31, colorRed, 3, .7f );

	const int  count   = FailureRowsJK3( state.GetBool( "missionFailedSelect" ) );
	const int  focus   = state.GetInt( "missionFailedChoice" );
	const bool focused = focus >= 0 && focus < count;
	if ( focused ) {
		FailurePictureJK3( 170, FailureRowYJK3( focus ) - 2, 300, 24, "jk3/classic/menu_buttonback", colorWhite );
	}
	// Item_TextColor pulses every component between full and 80% focus.
	const float	 light = .9f - .1f * idMath::Sin( float( gameLocal.realClientTime / 75 ) );
	const idVec4 pulse( light, light, light, light );
	for ( int i = 0; i < count; ++i ) {
		const char *text = common->GetLocalizedString( va( "#str_%d", 91001015 + i ) );
		jkxClassicMatchHud::CenterMenuLine( text, FailureRowYJK3( i ), 300, 20, i == focus ? pulse : gold, 4, 1 );
	}
	if ( focused ) {
		const char *caption = common->GetLocalizedString( va( "#str_%d", 91001019 + focus ) );
		jkxClassicMatchHud::CenterMenuLine( caption, 458, 632, 22, idVec4( 1, .682f, 0, .8f ), 4, 1, true );
	}
	if ( state.GetBool( "selection_pointer" ) ) {
		FailurePictureJK3( state.GetInt( "selection_x" ), state.GetInt( "selection_y" ), 24, 24, "jk3/classic/cursor1",
						   colorWhite );
	}
	renderSystem->SetColor( colorWhite );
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
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( true );
	if ( !academy ) {
		DrawFailureLineJK2( "#str_90067100", failureHeadingJK2 );
		DrawFailureLineJK2( reason, failureReasonJK2 );
		DrawFailureLineJK2( "#str_90067102", failureReloadJK2 );
	} else {
		DrawFailureMenuJK3( player.spawnArgs, reason );
	}
	renderSystem->SetUseUIViewportFor2D( viewport );
}
} // namespace jkx
