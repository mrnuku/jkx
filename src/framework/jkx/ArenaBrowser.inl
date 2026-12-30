// Copyright (C) 2026 JKX
// Outcast joinserver.menu has seven slot-three footer highlights. With
// zero appearanceIncrement, Menu_Paint advances once per distinct time,
// including while all highlights are hidden. The labels stay clickable.
static void Session_ArenaJoinAppearance( idUserInterface *gui, int now ) {
	const int count = gui->State( ).GetInt( "join.appearanceCount" );
	if ( count >= 3 || !gui->State( ).GetBool( "join.classic" ) || gui->State( ).GetBool( "join.info.academy" ) ||
		 gui->State( ).GetBool( "join.extended" ) || now <= gui->State( ).GetInt( "join.appearanceTime" ) ) {
		return;
	}
	gui->SetStateInt( "join.appearanceTime", now );
	gui->SetStateInt( "join.appearanceCount", count + 1 );
	gui->StateChanged( now );
}

static jkx::hostMode_t ArenaServerMode( const networkServer_t &server ) {
	const idDict &info = server.serverInfo;
	if ( idStr::Icmp( info.GetString( "fs_game" ), "jkx" ) ) {
		return jkx::hostMode_t::Automatic;
	}
	const idStr type = info.GetString( "si_gameType" );
	if ( !type.Icmp( "DM" ) ) {
		const int rules = info.GetBool( "si_managedMatch" ) || info.GetInt( "si_arenaCampaign" ) > 0
							  ? 0
							  : info.GetInt( "si_jkRules" );
		return rules == 1 ? jkx::hostMode_t::Holocron : rules == 2 ? jkx::hostMode_t::Master : jkx::hostMode_t::Free;
	}
	if ( !type.Icmp( "Duel" ) ) {
		return server.academyMap && !info.GetBool( "si_managedMatch" ) && info.GetBool( "si_powerDuel" )
				   ? jkx::hostMode_t::PowerDuel
				   : jkx::hostMode_t::Duel;
	}
	if ( !type.Icmp( "Team DM" ) || !type.Icmp( "CTF" ) ) {
		const idStr path = info.GetString( "si_map" );
		for ( int i = 0; i < fileSystem->GetNumMaps( ); ++i ) {
			const idDict *map = fileSystem->GetMapDecl( i );
			if ( map && !path.Icmp( map->GetString( "path" ) ) && map->FindKey( "arenaOrder" ) ) {
				if ( !type.Icmp( "Team DM" ) ) {
					return server.academyMap && map->GetBool( "Siege" ) ? jkx::hostMode_t::Siege
																		: jkx::hostMode_t::Team;
				}
				return !server.academyMap && info.GetBool( "si_jkCTY" ) && map->GetBool( "CTY" ) &&
							   !info.GetBool( "si_managedMatch" ) && info.GetInt( "si_arenaCampaign" ) <= 0
						   ? jkx::hostMode_t::Ysalamiri
						   : jkx::hostMode_t::Capture;
			}
		}
	}
	return jkx::hostMode_t::Automatic;
}

static jkx::hostMode_t VisibleArenaServers( idUserInterface *gui, idServerScan &servers, idList<int> &visible ) {
	servers.VisibleServers( visible );
	const int title = gui->State( ).GetBool( "join.extended" ) ? 0 : Session_ClassicArenaTitle( );
	if ( title && gui->State( ).GetBool( "join.arenaAcademy" ) != ( title == 3 ) ) {
		// The cached page may still hold the other game's mode list.
		gui->SetStateInt( "join.arenaMode", 0 );
		gui->SetStateBool( "join.arenaAcademy", title == 3 );
	}
	const jkx::hostMode_t mode = static_cast<jkx::hostMode_t>( gui->State( ).GetInt( "join.arenaMode" ) );
	if ( ( !title && mode == jkx::hostMode_t::Automatic ) ||
		 idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" ) ||
		 idStr::Icmp( cvarSystem->GetCVarString( "cg_hudStyle" ), "classic" ) ) {
		return jkx::hostMode_t::Automatic;
	}
	int count = 0;
	for ( int i = 0; i < visible.Num( ); ++i ) {
		const networkServer_t &server = servers[ visible[ i ] ];
		if ( title && ( idStr::Icmp( server.serverInfo.GetString( "fs_game" ), "jkx" ) ||
						server.academyMap != ( title == 3 ) ) ) {
			continue;
		}
		if ( mode == jkx::hostMode_t::Automatic || ArenaServerMode( server ) == mode ) {
			visible[ count++ ] = visible[ i ];
		}
	}
	visible.SetNum( count );
	return mode;
}

static void Session_PublishArenaMode( idUserInterface *gui, idServerScan &servers, jkx::hostMode_t arenaMode ) {
	if ( Session_ClassicArenaTitle( ) && !gui->State( ).GetBool( "join.extended" ) ) {
		ArenaModeChoices( gui, gui->State( ).GetBool( "join.arenaAcademy" ), true );
	}
	gui->SetStateBool( "join.hasFilters", servers.HasActiveFilters( ) || arenaMode != jkx::hostMode_t::Automatic );
	gui->SetStateInt( "join.gameType", servers.GetGameTypeFilter( ) );
	gui->SetStateString( "join.gameTypeName", idServerScan::GameTypeFilterName( servers.GetGameTypeFilter( ) ) );
	if ( arenaMode != jkx::hostMode_t::Automatic ) {
		const bool academy = gui->State( ).GetBool( "join.arenaAcademy" );
		gui->SetStateInt( "join.gameType", static_cast<int>( arenaMode ) );
		gui->SetStateString( "join.gameTypeName", common->GetLanguageDict( )->GetString(
													  va( "#str_%d", jkx::HostModeLabel( academy, arenaMode ) ) ) );
	}
}

static bool Session_ArenaDetails( idUserInterface *gui, idServerScan &servers, int index, bool locked, idStr &address,
								  idStrList &players, idStrList &settings ) {
	const bool classic = !idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" ) &&
						 !idStr::Icmp( cvarSystem->GetCVarString( "cg_hudStyle" ), "classic" );
	idStrList  roster;
	const bool described =
		servers.GetServerDetails( index, address, players, settings, classic && locked ? &roster : NULL );
	const bool arena =
		described && classic && locked && !idStr::Icmp( servers[ index ].serverInfo.GetString( "fs_game" ), "jkx" );
	if ( gui->State( ).GetBool( "join.info.open" ) &&
		 ( !arena || address.Icmp( gui->State( ).GetString( "join.detail.address" ) ) ) ) {
		gui->HandleNamedEvent( "joinInfoHide" );
	}
	if ( !arena || address.Icmp( gui->State( ).GetString( "join.detail.address" ) ) ) {
		if ( gui->State( ).GetBool( "join.password.open" ) || *gui->State( ).GetString( "join.password" ) ) {
			gui->HandleNamedEvent( "joinPasswordClear" );
		}
	}
	gui->SetStateBool( "join.info.available", arena );
	const bool academy = arena ? servers[ index ].academyMap
							   : classic && jkx::InstalledHomes( ).ForMode( jkx::PreferredHome( ), true ).title == 3;
	gui->SetStateBool( "join.classic", classic );
	gui->SetStateBool( "join.info.academy", classic && academy );
	if ( classic && academy ) {
		const idStr label = common->GetLanguageDict( )->GetString( "#str_91211208" );
		gui->SetStateString( "join.exit", label == "#str_91211208" ? "" : label.c_str( ) );
	}
	if ( !classic && gui->State( ).GetBool( "join.lookup.open" ) ) {
		gui->HandleNamedEvent( "joinLookupHide" );
	}
	if ( !classic && gui->State( ).GetBool( "join.newFavorite.open" ) ) {
		gui->HandleNamedEvent( "joinFavoriteDismiss" );
	}
	if ( classic ) {
		// joinserver.menu has its own string bank. A common address
		// can appear on either title's server page after a refresh.
		const int bank = academy ? 91211000 : 90071000;
		for ( int i = 0; i < 38; ++i ) {
			const idStr token = va( "#str_%d", bank + i );
			const idStr value = common->GetLanguageDict( )->GetString( token );
			gui->SetStateString( va( "join.browser.label%d", i ), value == token ? "" : value.c_str( ) );
		}
		const int	rate   = cvarSystem->GetCVarInteger( "net_clientMaxRate" );
		const int	preset = rate == 4000 ? 6 : rate == 5000 ? 7 : rate == 25000 ? 8 : -1;
		const idStr value =
			preset < 0 ? va( "%d", rate ) : gui->State( ).GetString( va( "join.browser.label%d", preset ) );
		gui->SetStateString( "join.browser.rate", value.c_str( ) );
		const int	first	   = academy ? 91210966 : 90070958;
		const char *fallback[] = { "#str_200260",
								   "#str_200028",
								   "",
								   "#str_232772",
								   "",
								   "#str_233850",
								   "#str_233850",
								   "",
								   "#str_42926",
								   "",
								   "#str_234260",
								   "#str_234260",
								   "#str_200025",
								   "",
								   "#str_200292",
								   "#str_200293",
								   "#str_200190",
								   "#str_234261",
								   "#str_200242",
								   "",
								   "#str_234261",
								   "",
								   "#str_200190",
								   "" };
		for ( int i = 0; i < 24; ++i ) {
			// Both password menus reuse the Advanced Server Done label.
			const int	label = i == 8 ? ( academy ? 91210934 : 90070931 ) : first + ( i > 8 ? i - 1 : i );
			const idStr token = va( "#str_%d", label );
			const idStr text  = common->GetLanguageDict( )->GetString( token );
			gui->SetStateString( va( "join.info.label%d", i ),
								 text.IsEmpty( ) || text == token
									 ? ( *fallback[ i ] ? common->GetLanguageDict( )->GetString( fallback[ i ] ) : "" )
									 : text.c_str( ) );
		}
		for ( int i = 0; i + 2 < roster.Num( ); i += 3 ) {
			gui->SetStateString( va( "join.info.number%d", i / 3 ), va( "%d", i / 3 ) );
			gui->SetStateString( va( "join.info.score%d", i / 3 ), roster[ i ].c_str( ) );
			gui->SetStateString( va( "join.info.ping%d", i / 3 ), roster[ i + 1 ].c_str( ) );
			gui->SetStateString( va( "join.info.name%d", i / 3 ),
								 Session_RetainedColoredText( roster[ i + 2 ].c_str( ), 64, 1 ).c_str( ) );
		}
	}
	return described;
}

#ifndef ID_DEDICATED
static void Session_ResetArenaFilter( idUserInterface *gui ) {
	gui->SetStateInt( "join.arenaMode", 0 );
}
#endif
