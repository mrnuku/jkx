// Copyright (C) 2026 JKX
#include "../ArenaSpecial.h"
#include "../PlayerSetup.h"

static int CurrentJoinStripMP( const jkx::controls_t &state );

// CG_ParseServerinfo publishes these read-only About fields in both
// games. Read the current server dictionary so a remote client never
// displays its own listen-server defaults after reconnecting.
static idStr AboutValueMP( const idDict &page, int row, int type ) {
	const idDict &server = gameLocal.serverInfo;
	switch ( row ) {
		case 0:
			return server.GetString( "si_name" );
		case 1:
			return networkSystem->GetServerAddress( );
		case 2:
			return server.GetString( "si_map" );
		case 3: {
			const char *label = page.GetString( va( "about_type%d_text", type ) );
			return *label ? common->GetLocalizedString( label ) : server.GetString( "si_gameType" );
		}
		case 4:
			return server.GetString( "si_maxPlayers" );
		case 5:
			return server.GetString( "si_timeLimit" );
		case 6:
			return server.GetString( "si_fragLimit" );
		case 7:
			return server.GetString( "si_captureLimit" );
		case 8:
			return server.GetString( "duel_fraglimit" );
		case 9:
			return server.GetString( "bot_minPlayers" );
		case 10:
			return cvarSystem->GetCVarString( "si_version" );
		default:
			return "";
	}
}

static void DrawPausePopupMP( const jkx::controls_t &state, int time, controlLabels_t &labels ) {
	const bool about = state.popup == jkx::pausePopup_t::ABOUT;
	const bool	  join	= state.popup == jkx::pausePopup_t::JOIN;
	const int	  type	= about ? jkx::JoinModeMP( ) : -1;
	const idDict &page	= *state.page;
	const int	  count = page.GetInt( about ? "about_count" : join ? "join_count" : "vote_count" );
	for ( int i = 0; i < count; ++i ) {
		const idStr slot = va( about ? "about%d" : join ? "join%d" : "vote%d", i );
		if ( join && !state.JoinVisible( i ) ) {
			continue;
		}
		if ( about &&
			 !jkx::SetupGateMP( true, type, page.GetInt( slot + "_showcvar" ), page.GetInt( slot + "_hidecvar" ) ) ) {
			continue;
		}
		const idVec4 rect	= page.GetVec4( slot + "_rect" );
		const float	 offset = page.GetFloat( slot + "_textalignx" );
		const float	 x		= rect.x + offset;
		const float	 y		= rect.y + page.GetFloat( slot + "_textaligny" );
		const int	 face	= page.GetInt( slot + "_font" );
		const float	 scale	= page.GetFloat( slot + "_textscale" );
		const int	 align	= page.GetInt( slot + "_textalign" );
		const char	*label	= common->GetLocalizedString( page.GetString( slot + "_text" ) );
		const idVec4 color =
			!about && state.row == i
				? page.GetVec4( join ? "join_focuscolor" : "vote_focuscolor", "1 1 1 1" ) * jkx::MenuFocusPulse( time )
				: page.GetVec4( slot + "_forecolor", "1 1 1 1" );
		const float	 bottom = rect.y + rect.w;
		if ( !about ) {
			labels( slot, label, x, y, rect.z, color, face, scale, align, y, bottom, false );
			continue;
		}
		idStr value = AboutValueMP( page, i, type );
		value.RemoveColors( );
		value.Replace( "\n", " " );
		value.Replace( "\r", " " );
		// Item_SetTextExtents centers the version label and its value together.
		// The other Item_TextField rows place the value eight units after the label.
		if ( align == 1 ) {
			idStr line = label;
			line += " ";
			line += value;
			// Academy places the version baseline near the bottom of the
			// row. Fit the retained line above it, not in the space below.
			const bool	baseline = y - rect.y > bottom - y;
			const float top		 = baseline ? rect.y : y;
			labels( slot, line, x, top, rect.z, color, face, scale, align, top, baseline ? y : bottom, false );
		} else {
			labels( slot, label, x, y, offset, color, face, scale, align, y, bottom, false );
			labels( va( "aboutValue%d", i ), value, x + 8, y, rect.z - offset - 8, color, face, scale, 0, y, bottom,
					false );
		}
	}
}
