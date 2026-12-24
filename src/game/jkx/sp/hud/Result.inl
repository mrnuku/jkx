#include "Result.h"

namespace jkx {
static void DrawMissionFailureSP( const idPlayer &player ) {
	const bool academy = gameLocal.CampaignTitle( ) == GAME_JK3;
	// A loss during a camera sequence may not yet open Academy's failure
	// menu. Retry on later frames instead of consuming the reason early.
	if ( !ShowResultSP( gameLocal.time, player.spawnArgs.GetInt( "missionStatusDeadTime" ), player.health <= 0,
						player.spawnArgs.GetBool( "missionStatusShow" ), gameLocal.IsPresentationMenuPaused( ),
						academy && ( gameLocal.inCinematic || gameLocal.GetCamera( ) ) ) ) {
		return;
	}
	const char *reason = player.spawnArgs.GetString( "mission_status_reason" );
	if ( !*reason ) {
		reason = academy ? "#str_91130401" : "#str_90067101";
	}
	const idVec4 red( 1.f, .125f, .125f, 1.f );
	const bool	 viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( true );
	// Keep Q4's real restart and menu controls. The Academy heading and
	// reason follow the top banner in missionfailed.menu.
	jkxClassicMatchHud::Text( common->GetLocalizedString( academy ? "#str_91130400" : "#str_90067100" ), 320,
							  academy ? 32 : 242, 580, red, 1.6f );
	jkxClassicMatchHud::Text( common->GetLocalizedString( reason ), 320, academy ? 69 : 272, 580, red,
							  academy ? 1.1f : 1.6f );
	jkxClassicMatchHud::Text( common->GetLocalizedString( academy ? "#str_91130402" : "#str_90067102" ), 320, 458, 610,
							  idVec4( 0, 1, 1, 1 ) );
	renderSystem->SetUseUIViewportFor2D( viewport );
}
} // namespace jkx
