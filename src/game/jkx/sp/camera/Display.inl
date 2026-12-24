#include "Interface.h"
#include "../../mp/hud/ClassicHud.h"

static idCVar cg_centertime( "cg_centertime", "3", CVAR_GAME | CVAR_CHEAT | CVAR_FLOAT,
							 "Seconds to display center prints in Outcast and multiplayer" );

static void DrawCameraBarsSP( ) {
	if ( gameLocal.isMultiplayer || !gameLocal.world || gameLocal.CampaignTitle( ) == jkx::TITLE_UNSET ) {
		return;
	}
	const idDict &state = gameLocal.world->spawnArgs;
	if ( !state.FindKey( "camera_bar_time" ) ) {
		return;
	}
	const bool				academy = gameLocal.CampaignTitle( ) == jkx::GAME_JK3;
	const jkx::cameraBars_t bars	= jkx::CameraBarsSP( academy, state.GetBool( "camera_bars" ),
														 gameLocal.time - state.GetInt( "camera_bar_time" ) );
	if ( bars.alpha > 0 ) {
		const bool viewport = renderSystem->GetUseUIViewportFor2D( );
		renderSystem->SetUseUIViewportFor2D( false );
		const idMaterial *white = declManager->FindMaterial( "_white" );
		renderSystem->SetColor4( 0, 0, 0, bars.alpha );
		renderSystem->DrawStretchPic( 0, 0, 640, bars.top, 0, 0, 1, 1, white );
		renderSystem->DrawStretchPic( 0, 480 - bars.bottom, 640, bars.bottom, 0, 0, 1, 1, white );
		renderSystem->SetColor( colorWhite );
		renderSystem->SetUseUIViewportFor2D( viewport );
	}
}

static void DrawScrollTextSP( const idDict &state ) {
	const int	lines = state.GetInt( "script_scroll_lines" );
	const float top	  = jkx::ScrollTextY( gameLocal.time - state.GetInt( "script_scroll_time" ) );
	// CG_DrawScrollText advances one pixel every 50 ms, spacing lines at
	// one and a half font heights for the taller Asian scripts.
	if ( !lines || !state.GetInt( "script_scroll_time" ) || top + lines * 30 < 1 ) {
		return;
	}
	const idVec4 color = state.GetVec4( "script_scroll_color", "0 0 0 0" );
	for ( int i = 0; i < lines; ++i ) {
		const float y = top + i * 30;
		if ( y > 480 ) {
			break;
		}
		if ( y + 30 >= 1 ) {
			jkxClassicMatchHud::Text( state.GetString( va( "script_scroll_%d", i ) ), 8, y + 10, 624, color, 1.3f,
									  false, true );
		}
	}
}

static void DrawCenterTextSP( const idDict &state, bool academy ) {
	const char *text	 = state.GetString( "script_center" );
	const int	duration = jkx::CenterDurationSP( academy, cg_centertime.GetFloat( ) );
	const int	start	 = state.GetInt( "script_center_time" );
	if ( !*text || !start || !jkx::ShowCenterTextSP( gameLocal.time - start, duration, gameLocal.inCinematic ) ) {
		return;
	}
	idVec4 color = state.GetVec4( "script_center_color", "1 1 1 1" );
	if ( color == vec4_zero ) {
		color = colorWhite;
	}
	const float height = jkxClassicMatchHud::FontMetrics( "" ).y;
	float		y	   = state.GetFloat( "script_center_y", "120" ) - height * .5f;
	for ( const char *c = text; *c; ++c ) {
		if ( *c == '\n' ) {
			y -= height;
		}
	}
	while ( *text ) {
		const char *end = strchr( text, '\n' );
		const idStr line( text, 0, end ? int( end - text ) : idStr::Length( text ) );
		jkxClassicMatchHud::Proportional( line, 320, y, 640, color, 1.f, true );
		if ( !end ) {
			break;
		}
		text = end + 1;
		y += height;
	}
}

static void DrawCampaignInterfaceSP( bool center ) {
	if ( gameLocal.isMultiplayer || !gameLocal.world || gameLocal.CampaignTitle( ) == jkx::TITLE_UNSET ) {
		return;
	}
	const idDict &state	   = gameLocal.world->spawnArgs;
	const bool	  academy  = gameLocal.CampaignTitle( ) == jkx::GAME_JK3;
	const bool	  viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	if ( center ) {
		DrawCenterTextSP( state, academy );
	} else {
		DrawScrollTextSP( state );
	}
	renderSystem->SetUseUIViewportFor2D( viewport );
}
