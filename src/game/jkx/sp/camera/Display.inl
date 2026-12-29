// Copyright (C) 2026 JKX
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
		if ( idUserInterface *gui = jkx::StatusDocument( jkx::STATUS_MESSAGES ) ) {
			gui->SetStateString( "phase", "bars" );
			gui->SetStateFloat( "alpha", bars.alpha );
			gui->SetStateFloat( "barTop", bars.top );
			gui->SetStateFloat( "barBottom", bars.bottom );
			gui->StateChanged( gameLocal.time );
			gui->Redraw( gameLocal.time );
		}
		renderSystem->SetUseUIViewportFor2D( viewport );
	}
}

static void DrawMessageSP( const char *phase, const char *text, float top, float font, float line,
						   const idVec4 &color ) {
	if ( idUserInterface *gui = jkx::StatusDocument( jkx::STATUS_MESSAGES ) ) {
		gui->SetStateString( "phase", phase );
		gui->SetStateString( "message", text );
		gui->SetStateFloat( "messageTop", top );
		gui->SetStateFloat( "fontSize", font );
		gui->SetStateFloat( "lineHeight", line );
		gui->SetStateFloat( "red", color.x );
		gui->SetStateFloat( "green", color.y );
		gui->SetStateFloat( "blue", color.z );
		gui->SetStateFloat( "alpha", color.w );
		gui->StateChanged( gameLocal.time );
		gui->Redraw( gameLocal.time );
	}
}

static void DrawScrollTextSP( idDict &state ) {
	const int start = state.GetInt( "script_scroll_time" );
	if ( !start ) {
		return;
	}
	const int lines	 = state.GetInt( "script_scroll_lines" );
	const int top	 = int( jkx::ScrollTextY( gameLocal.time - start ) );
	const float font   = jkxClassicMatchHud::FontMetrics( "M" ).y;
	const int	height = jkx::ScrollLineHeightSP( font );
	if ( jkx::ScrollFinishedSP( top, lines, height ) ) {
		// Expiration is final, even if a later HUD scale change would
		// otherwise bring the last line back onto the screen.
		state.Delete( "script_scroll_time" );
		return;
	}
	const idVec4 color = state.GetVec4( "script_scroll_color", "0 0 0 0" );
	// CG_ScrollText already wrapped the text at command time. Keep empty
	// lines and the original spacing as the visible window advances.
	const int first = Max( 0, -top / height );
	idStr	  visible;
	for ( int i = first; i < lines; ++i ) {
		const int y = top + i * height;
		if ( y > 480 ) {
			break;
		}
		if ( i > first ) {
			visible += '\n';
		}
		visible += state.GetString( va( "script_scroll_%d", i ) );
	}
	if ( !visible.IsEmpty( ) ) {
		DrawMessageSP( "scroll", visible, top + first * height, font, height, color );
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
	DrawMessageSP( "center", text, y, height, height, color );
}

static void DrawCampaignInterfaceSP( bool center ) {
	if ( gameLocal.isMultiplayer || !gameLocal.world || gameLocal.CampaignTitle( ) == jkx::TITLE_UNSET ) {
		return;
	}
	idDict	  &state	= gameLocal.world->spawnArgs;
	const bool academy	= gameLocal.CampaignTitle( ) == jkx::GAME_JK3;
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	if ( center ) {
		DrawCenterTextSP( state, academy );
	} else {
		DrawScrollTextSP( state );
	}
	renderSystem->SetUseUIViewportFor2D( viewport );
}
