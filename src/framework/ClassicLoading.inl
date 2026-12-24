static void DrawClassicLoadBar( idUserInterface &gui, const char *title, bool opening ) {
	// CG_LoadBar uses nine 40-unit ticks. Its left cap faces backwards.
	const float		  y		= opening ? 443.f : 448.f;
	const float		  width = Session_LoadTickWidth( gui.State( ).GetFloat( "map_loading" ) );
	const idMaterial *bar	= declManager->FindMaterial( va( "%s/classic/mp_levelload", title ), false );
	const idMaterial *cap	= declManager->FindMaterial( va( "%s/classic/load_tick_cap", title ), false );
	const idMaterial *tick	= declManager->FindMaterial( va( "%s/classic/load_tick2", title ), false );
	renderSystem->SetColor( colorWhite );
	if ( bar && cap && tick ) {
		renderSystem->DrawStretchPic( 112, y, 416, 32, 0, 0, 1, 1, bar );
		renderSystem->DrawStretchPic( 132, y + 12, 8, 8, 1, 0, 0, 1, cap );
		if ( width > 0 ) {
			renderSystem->DrawStretchPic( 140, y + 12, width, 8, 0, 0, 1, 1, tick );
		}
		renderSystem->DrawStretchPic( 140 + width, y + 12, 8, 8, 0, 0, 1, 1, cap );
	}
}

static void DrawArenaLoadLine( const char *line, float &y ) {
	if ( line && *line ) {
		DrawSummaryTextJK2( line, 322, y + 2, 570, 18, colorBlack, true );
		DrawSummaryTextJK2( line, 320, y, 570, 18, colorWhite, true );
		y += 27;
	}
}

static bool DrawClassicLoading( idUserInterface &gui, const idMaterial *white, const idDict &server ) {
	const char *title = gui.GetStateString( "classic_load" );
	if ( !*title || gui.State( ).GetBool( "classic_continue" ) ||
		 idStr::Icmp( cvarSystem->GetCVarString( "cg_hudStyle" ), "classic" ) ||
		 !declManager->FindMaterial( va( "%s/classic/mp_levelload", title ), false ) ) {
		return false;
	}
	const bool	opening = gui.State( ).GetBool( "classic_opening" );
	const char *message = opening ? common->GetLanguageDict( )->GetString( "#str_91130205" ) : "";
	if ( opening && ( !*message || !idStr::Icmp( message, "#str_91130205" ) ) ) {
		return false;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	renderSystem->SetColor( opening ? colorBlack : colorWhite );
	renderSystem->DrawStretchPic( 0, 0, 640, 480, 0, 0, 1, 1,
								  opening ? white
										  : declManager->FindMaterial( gui.GetStateString( "loading_bkgnd" ) ) );
	renderSystem->SetUseUIViewportFor2D( true );
	if ( opening ) {
		const idVec4 blue( .567f, .685f, 1.f, .75f );
		const char	*line = message;
		float		 y	  = 140;
		while ( *line ) {
			const int	size = int( strcspn( line, "\r\n" ) );
			const idStr text( line, 0, size );
			DrawSummaryTextJK2( text, 320, y, 600, 22, blue, true );
			y += 24;
			line += size;
			line += strspn( line, "\r\n" );
		}
	} else {
		float y = 96;
		DrawArenaLoadLine( common->GetLocalizedString( "#str_102087" ), y );
		y = 148;
		if ( !cvarSystem->GetCVarBool( "net_serverDedicated" ) && idAsyncNetwork::client.IsActive( ) ) {
			const idStr name = Session_RetainedColoredText( server.GetString( "si_name" ), 96, 1 );
			DrawArenaLoadLine( name, y );
			if ( server.GetBool( "si_pure" ) ) {
				DrawArenaLoadLine( common->GetLocalizedString( "#str_200073" ), y );
			}
			const idStr motd = Session_RetainedColoredText( server.GetString( "si_motd" ), 256, 1 );
			DrawArenaLoadLine( motd, y );
			y += 10;
		}
		DrawArenaLoadLine( gui.GetStateString( "loading_levelname" ), y );
		DrawArenaLoadLine( gui.GetStateString( "server_gametype" ), y );
		if ( server.GetInt( "si_timeLimit" ) > 0 ) {
			DrawArenaLoadLine(
				va( "%s %d", common->GetLocalizedString( "#str_200061" ), server.GetInt( "si_timeLimit" ) ), y );
		}
		const idStr limit = Session_GetMPLoadLimitString( server );
		DrawArenaLoadLine( limit, y );
	}
	DrawClassicLoadBar( gui, title, opening );
	renderSystem->SetUseUIViewportFor2D( viewport );
	return true;
}
