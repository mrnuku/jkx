// Copyright (C) 2026 JKX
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
		y += 22;
	}
}

static void DrawLoadEquipment( const idDict &player, bool force ) {
	// CG_DrawLoadForce uses showPowers order, excluding passive saber
	// skills and jump. Inventory bits here are native JKX weapon slots.
	static const char *const powers[]  = { "absorb", "heal",  "protect", "mindtrick", "speed", "push",
										   "pull",	 "sight", "drain",	 "lightning", "rage",  "grip" };
	static const char *const symbols[] = { "lt_absorb", "lt_heal", "lt_protect", "lt_telepathy", "speed",	"push",
										   "pull",		"sight",   "dk_drain",	 "dk_l1",		 "dk_rage", "dk_grip" };
	static const char *const weapons[] = { "briar", "blaster",	 "lightsaber", "disruptor", "bowcaster", "repeater",
										   "demp2", "flechette", "merrsonn",   "thermal",	"tripmine",	 "detpack",
										   "melee", "briar",	 "c_rifle",	   "stunbaton" };
	static const int		 slots[]   = { 15, 12, 2, 0, 1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 14, 13 };
	const idMaterial		*icons[ 16 ];
	int						 count = 0;
	for ( int i = 0; i < ( force ? 12 : 16 ); ++i ) {
		if ( force ? player.GetInt( va( "force_%s_level", powers[ i ] ) ) <= 0
				   : !( player.GetInt( "weapon_bits" ) & ( 1 << slots[ i ] ) ) ) {
			continue;
		}
		const idMaterial *icon = declManager->FindMaterial(
			va( "jk3/classic/%c_icon_%s", force ? 'f' : 'w', force ? symbols[ i ] : weapons[ slots[ i ] ] ), false );
		if ( icon ) {
			icons[ count++ ] = icon;
		}
	}
	const int size = force ? 40 : 60;
	for ( int start = 0; start < count; start += 8 ) {
		const int row = Min( 8, count - start );
		const int y	  = force ? ( count <= 8 ? 385 : start ? 400 : 360 ) : ( count <= 8 ? 280 : start ? 305 : 260 );
		const int x	  = Session_LoadRowStart( row, force );
		for ( int j = 0; j < row; ++j ) {
			renderSystem->DrawStretchPic( x + j * ( size + 12 ), y, size, size, 0, 0, 1, 1, icons[ start + j ] );
		}
	}
}

static void DrawCampaignLoad( const char *name, const idDict &player ) {
	const idMaterial *shot = declManager->FindMaterial( va( "jk3/loading/%s", name ), false );
	if ( !shot ) {
		shot = declManager->FindMaterial( "jk3/loading/unknownmap" );
	}
	renderSystem->DrawStretchPic( 25, 31, 266, 200, 0, 0, 1, 1, shot );
	DrawLoadEquipment( player, false );
	DrawLoadEquipment( player, true );
	const idDeclEntityDef *presentation =
		static_cast<const idDeclEntityDef *>( declManager->FindType( DECL_ENTITYDEF, "jk3_presentation", false ) );
	if ( !presentation ) {
		return;
	}
	const char *key = presentation->dict.GetString( va( "briefing_%s", name ) );
	if ( !*key ) {
		return;
	}
	const char *text = common->GetLanguageDict( )->GetString( key );
	int			y	 = 20;
	while ( *text && y < 350 ) {
		int length = int( strcspn( text, "\r\n" ) );
		if ( length > 45 ) {
			int split = 45;
			while ( split > 0 && text[ split ] != ' ' ) {
				--split;
			}
			if ( split ) {
				length = split;
			}
		}
		const idStr line( text, 0, length );
		DrawSummaryTextJK2( line, 295, y, 330, 14, colorWhite );
		text += length;
		text += strspn( text, " \r\n" );
		y += 16;
	}
}

static void DrawArenaLoadRules( const idDict &server, bool academy, bool siege, float &y ) {
	const char *type = server.GetString( "si_gameType" );
	const bool	duel = !idStr::Icmp( type, "Tourney" ) || server.GetBool( "si_powerDuel" );
	const int	base = academy ? 91205146 : 90000573;
	if ( siege ) {
		return;
	}
	if ( server.GetBool( "g_forceBasedTeams" ) ) {
		DrawArenaLoadLine( common->GetLocalizedString( va( "#str_%d", base + 5 ) ), y );
	}
	const bool disabled = server.GetInt( "g_forcePowerDisable" ) != 0;
	const int  rank		= server.GetInt( "g_maxForceRank" );
	if ( !disabled && server.FindKey( "g_maxForceRank" ) ) {
		const idStr label = common->GetLocalizedString( va( "#str_%d", base ) );
		const idStr level =
			common->GetLocalizedString( va( "#str_%d", base + 8 + ( rank > 0 && rank < 8 ? rank : 7 ) ) );
		DrawArenaLoadLine( label + " " + level, y );
	}
	if ( server.GetInt( duel ? "g_duelWeaponDisable" : "g_weaponDisable" ) ) {
		DrawArenaLoadLine( common->GetLocalizedString( va( "#str_%d", base + 2 ) ), y );
	}
	if ( disabled ) {
		DrawArenaLoadLine( common->GetLocalizedString( va( "#str_%d", base + 3 ) ), y );
	}
	const int rule = Session_ArenaRule( type, academy, server.GetBool( "si_powerDuel" ) );
	if ( rule ) {
		DrawArenaLoadLine( common->GetLocalizedString( va( "#str_%d", rule ) ), y );
		if ( rule != 91205171 && rule != 90000598 ) {
			DrawArenaLoadLine( common->GetLocalizedString( va( "#str_%d", rule + 1 ) ), y );
		}
	}
}

static bool DrawClassicLoading( idUserInterface &gui, const idMaterial *white, const idDict &server,
								const idDict &player ) {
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
	const bool campaign = gui.State( ).GetBool( "classic_campaign" ) && !opening;
	if ( campaign && !declManager->FindMaterial( "jk3/loading/load_back", false ) ) {
		return false;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	renderSystem->SetColor( opening ? colorBlack : colorWhite );
	renderSystem->DrawStretchPic(
		0, 0, 640, 480, 0, 0, 1, 1,
		opening
			? white
			: declManager->FindMaterial( campaign ? "jk3/loading/load_back" : gui.GetStateString( "loading_bkgnd" ) ) );
	renderSystem->SetUseUIViewportFor2D( true );
	if ( campaign ) {
		DrawCampaignLoad( gui.GetStateString( "classic_map" ), player );
	} else if ( opening ) {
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
		y = 123;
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
		DrawArenaLoadRules( server, !idStr::Icmp( title, "jk3" ), gui.State( ).GetBool( "classic_siege" ), y );
	}
	DrawClassicLoadBar( gui, title, opening );
	renderSystem->SetUseUIViewportFor2D( viewport );
	return true;
}
