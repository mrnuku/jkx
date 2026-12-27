#include "../ArenaSpecial.h"
#include "../PlayerSetup.h"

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

static void DrawPausePopupMP( const jkx::controls_t &state, int time ) {
	const bool about = state.popup == jkx::pausePopup_t::ABOUT;
	const int type = about
						 ? jkx::AboutGameTypeMP( gameLocal.gameType, state.academy,
												 gameLocal.gameType == GAME_TDM && gameLocal.mpGame.ObjectiveRoundMP( ),
												 rvDuelGameState::PowerDuel( ), jkx::HolocronMP( ),
												 jkx::JediMasterMP( ), jkx::CaptureYsalamiriMP( ) )
						 : -1;
	const idDict &page	= *state.page;
	const int	  count = page.GetInt( about ? "about_count" : "vote_count" );
	for ( int i = 0; i < count; ++i ) {
		const idStr slot = va( about ? "about%d" : "vote%d", i );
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
		const idVec4 color	= !about && state.row == i
								  ? page.GetVec4( "vote_focuscolor", "1 1 1 1" ) * jkx::MenuFocusPulse( time )
								  : page.GetVec4( slot + "_forecolor", "1 1 1 1" );
		const float	 bottom = rect.y + rect.w;
		if ( !about ) {
			SetupTextMP( label, x, y, rect.z, color, face, scale, align, y, bottom, false );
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
			SetupTextMP( line, x, y, rect.z, color, face, scale, align, y, bottom, false );
		} else {
			SetupTextMP( label, x, y, offset, color, face, scale, align, y, bottom, false );
			SetupTextMP( value, x + 8, y, rect.z - offset - 8, color, face, scale, 0, y, bottom, false );
		}
	}
}
