// Copyright (C) 2026 JKX
static bool Session_ArenaBrowserRequest( idSessionLocal &session, idUserInterface *gui, const char *request ) {
	if ( !idStr::Icmp( request, "joinExit" ) && session.guiRetainedMpPage && gui->State( ).GetBool( "join.classic" ) &&
		 gui->State( ).GetBool( "join.info.academy" ) ) {
		session.guiRetainedMpPage->SetStateBool( "play.leaving", true );
		session.BeginRetainedSubpage( gui, false, RETAINED_SUBPAGE_JOIN_GAME );
		return true;
	}
	if ( !idStr::Icmp( request, "joinDataRate" ) ) {
		if ( gui->State( ).GetBool( "join.classic" ) ) {
			// Both retail menus expose the same three byte rates. Keep the
			// native rate intact until the player explicitly chooses one.
			const int rate = cvarSystem->GetCVarInteger( "net_clientMaxRate" );
			cvarSystem->SetCVarInteger( "net_clientMaxRate", rate == 4000 ? 5000 : rate == 5000 ? 25000 : 4000 );
			session.PublishRetainedJoinGame( gui );
		}
		return true;
	}
	return false;
}

static void Session_SetArenaFilter( idSessionLocal &session, idUserInterface *gui, idServerScan &servers, bool academy,
									int mode ) {
	if ( servers.GetGameTypeFilter( ) ) {
		cvarSystem->SetCVarInteger( "gui_filter_gameType", 0 );
		servers.ApplyFilter( );
	}
	gui->SetStateBool( "join.arenaAcademy", academy );
	gui->SetStateInt( "join.arenaMode", mode );
	session.retainedJoinFirst = 0;
}

static bool Session_ArenaLookup( idSessionLocal &session, idUserInterface *gui, idServerScan &servers,
								 const char *request ) {
	static const char *const verbs[] = { "jkJoinMode" };
	int						 field, option;
	if ( Session_RetainedValueRequest( request, verbs, 1, field, option ) ) {
		const int title = Session_ClassicArenaTitle( );
		if ( title && option >= 0 && !gui->State( ).GetBool( "join.extended" ) ) {
			const int mode = ArenaModeChoices( gui, title == 3, true, option );
			if ( mode >= 0 ) {
				Session_SetArenaFilter( session, gui, servers, title == 3, mode );
				session.PublishRetainedJoinGame( gui );
			}
		}
		return true;
	}
	const bool openLookup	 = !idStr::Icmp( request, "joinLookupOpen" );
	const bool search		 = !idStr::Icmp( request, "joinLookupSearch" );
	const bool selectResult	 = !idStr::Icmp( request, "joinLookupPick" );
	const bool connectResult = !idStr::Icmp( request, "joinLookupJoin" );
	const bool lookupEscape	 = !idStr::Icmp( request, "joinLookupEscape" );
	if ( openLookup || search || selectResult || connectResult || lookupEscape ||
		 !idStr::Icmp( request, "joinLookupDone" ) ) {
		if ( !gui->State( ).GetBool( "join.classic" ) || gui->State( ).GetBool( "join.lookup.open" ) == openLookup ) {
			return true;
		}
		const bool academy = gui->State( ).GetBool( "join.info.academy" );
		const bool done	   = !openLookup && !search && !selectResult && !connectResult;
		if ( session.menuSoundWorld && !selectResult && ( academy || openLookup || connectResult ) ) {
			session.menuSoundWorld->PlayShaderDirectly( !academy	   ? "sound/jk2/interface/button1"
														: lookupEscape ? "sound/jk3/interface/esc"
																	   : "sound/jk3/interface/button1" );
		}
		if ( done ) {
			gui->HandleNamedEvent( "joinLookupHide" );
			return true;
		}
		// UI_BuildFindPlayerList searches stripped player names only. Keep the
		// submitted text independent of both edits and the browser's wider filter.
		const bool rebuild = openLookup || search;
		idStr	   needle  = Session_RetainedCreateText( gui, rebuild ? "join.lookup.query" : "join.lookup.term", 15 );
		needle.RemoveColors( );
		const int	row	  = gui->State( ).GetInt( selectResult ? "join.lookup.pick" : "join.lookup.selected", "-1" );
		const int	limit = 14;
		const idStr wanted =
			!rebuild && row >= 0 && row < limit ? gui->State( ).GetString( va( "join.lookup.addr%d", row ) ) : "";
		int			count	 = 0;
		int			selected = -1;
		idStr		target;
		idList<int> visible;
		VisibleArenaServers( gui, servers, visible );
		for ( int i = 0; needle.Length( ) && i < visible.Num( ) && count < limit; ++i ) {
			const int			   index  = visible[ i ];
			const networkServer_t &server = servers[ index ];
			if ( idStr::Icmp( server.serverInfo.GetString( "fs_game" ), "jkx" ) ) {
				continue;
			}
			idStr	  address;
			idStrList players, settings, roster;
			if ( !servers.GetServerDetails( index, address, players, settings, &roster ) ) {
				continue;
			}
			bool match = false;
			for ( int j = 2; !match && j < roster.Num( ); j += 3 ) {
				idStr name = roster[ j ];
				name.RemoveColors( );
				for ( int offset = 0; offset + needle.Length( ) <= name.Length( ); ++offset ) {
					if ( !idStr::Icmpn( name.c_str( ) + offset, needle.c_str( ), needle.Length( ) ) ) {
						match = true;
						break;
					}
				}
			}
			if ( !match ) {
				continue;
			}
			const idStr name = Session_RetainedColoredText( server.serverInfo.GetString( "si_name" ), 96, 1 );
			gui->SetStateString( va( "join.lookup.addr%d", count ), address.c_str( ) );
			gui->SetStateString( va( "join.lookup.name%d", count ), name.Length( ) ? name.c_str( ) : address.c_str( ) );
			if ( rebuild ? count == 0 : !wanted.Icmp( address.c_str( ) ) ) {
				selected = count;
				target	 = address;
				servers.RequestServerDetails( index );
				gui->SetStateString( "join.lookup.address", target.c_str( ) );
				gui->SetStateString(
					"join.lookup.map",
					Session_RetainedPlayerText( server.serverInfo.GetString( "si_mapName" ), 64, 1 ).c_str( ) );
				gui->SetStateInt( "join.lookup.players", roster.Num( ) / 3 );
				for ( int j = 0; j + 2 < roster.Num( ) && j < 96; j += 3 ) {
					gui->SetStateString( va( "join.lookup.score%d", j / 3 ), roster[ j ].c_str( ) );
					gui->SetStateString( va( "join.lookup.ping%d", j / 3 ), roster[ j + 1 ].c_str( ) );
					gui->SetStateString( va( "join.lookup.player%d", j / 3 ),
										 Session_RetainedColoredText( roster[ j + 2 ].c_str( ), 64, 1 ).c_str( ) );
				}
			}
			++count;
		}
		// UI_BuildFindPlayerList counts servers once even if several players match.
		// Consume the package placeholders in order. Never interpret a localized
		// string (including Outcast Spanish's %es) or a player name as printf.
		const char *token	= academy ? "#str_91210989" : "#str_90070981";
		const idStr pattern = common->GetLanguageDict( )->GetString( token );
		// The first %s is a plural ending. Count labels in the supplemental
		// banks and German "Server" need no ending. The second %s is the name.
		const char *language = cvarSystem->GetCVarString( "sys_lang" );
		const char *ending	 = "";
		if ( count != 1 ) {
			if ( !idStr::Icmp( language, "spanish" ) ) {
				ending = "es";
			} else if ( !*language || !idStr::Icmp( language, "english" ) || !idStr::Icmp( language, "french" ) ) {
				ending = "s";
			}
		}
		idStr		summary;
		bool		suffix = true;
		if ( !pattern.IsEmpty( ) && pattern != token ) {
			for ( int i = 0; i < pattern.Length( ); ++i ) {
				if ( pattern[ i ] == '%' && pattern[ i + 1 ] == 'd' ) {
					summary += va( "%d", count );
					++i;
				} else if ( pattern[ i ] == '%' && suffix && !idStr::Cmpn( pattern.c_str( ) + i, "%es", 3 ) ) {
					summary += count == 1 ? "" : "es";
					suffix = false;
					i += 2;
				} else if ( pattern[ i ] == '%' && pattern[ i + 1 ] == 's' ) {
					summary += suffix ? ending : needle.c_str( );
					suffix = false;
					++i;
				} else {
					summary += pattern[ i ];
				}
			}
		} else {
			summary = va( "%d", count );
		}
		gui->SetStateString( "join.lookup.summary", needle.IsEmpty( ) ? "" : summary.c_str( ) );
		gui->SetStateString( "join.lookup.term", needle.c_str( ) );
		gui->SetStateInt( "join.lookup.count", count );
		gui->SetStateInt( "join.lookup.selected", selected );
		if ( openLookup ) {
			gui->HandleNamedEvent( "joinLookupShow" );
		}
		gui->StateChanged( common->GetPresentationTime( ) );
		if ( connectResult && selected >= 0 ) {
			session.retainedJoinAddress = target;
			gui->HandleNamedEvent( "joinLookupHide" );
			session.PublishRetainedJoinGame( gui );
			session.HandleRetainedJoinGameRequest( gui, "joinServer" );
		}
		return true;
	}
	return false;
}

static bool Session_ArenaDialog( idSessionLocal &session, idUserInterface *gui, idServerScan &servers,
								 const char *request ) {
	const bool create = !idStr::Icmp( request, "joinNewFavorite" );
	const bool save	  = !idStr::Icmp( request, "joinSaveFavorite" );
	if ( create || save || !idStr::Icmp( request, "joinCancelFavorite" ) ) {
		if ( !gui->State( ).GetBool( "join.classic" ) || gui->State( ).GetBool( "join.newFavorite.open" ) == create ) {
			return true;
		}
		const bool academy = gui->State( ).GetBool( "join.info.academy" );
		if ( session.menuSoundWorld && ( academy || create || save ) ) {
			session.menuSoundWorld->PlayShaderDirectly( !academy		 ? "sound/jk2/interface/button1"
														: create || save ? "sound/jk3/interface/button1"
																		 : "sound/jk3/interface/esc" );
		}
		if ( create ) {
			gui->HandleNamedEvent( "joinFavoriteShow" );
			return true;
		}
		if ( save ) {
			const idStr address = Session_RetainedCreateText( gui, "join.newFavorite.address", 48 );
			if ( address.Length( ) && !servers.AddFavoriteAddress( address.c_str( ) ) ) {
				gui->SetStateString( "join.newFavorite.error",
									 va( common->GetLanguageDict( )->GetString( "#str_06734" ), address.c_str( ) ) );
				gui->StateChanged( common->GetPresentationTime( ) );
				return true;
			}
			gui->HandleNamedEvent( "joinFavoriteDismiss" );
			if ( address.Length( ) && servers.IsFavoritesOnly( ) ) {
				session.HandleRetainedJoinGameRequest( gui, "joinNewList" );
			} else {
				session.PublishRetainedJoinGame( gui );
			}
		} else {
			gui->HandleNamedEvent( "joinFavoriteDismiss" );
		}
		return true;
	}
	const bool cancel = !idStr::Icmp( request, "joinPasswordCancel" );
	if ( cancel || !idStr::Icmp( request, "joinPasswordDone" ) ) {
		if ( gui->State( ).GetBool( "join.password.open" ) ) {
			if ( session.menuSoundWorld && gui->State( ).GetBool( "join.info.academy" ) ) {
				session.menuSoundWorld->PlayShaderDirectly( cancel ? "sound/jk3/interface/esc"
																   : "sound/jk3/interface/button1" );
			}
			gui->HandleNamedEvent( cancel ? "joinPasswordClear" : "joinPasswordHide" );
		}
		return true;
	}
	const bool escape = !idStr::Icmp( request, "joinInfoEscape" );
	if ( escape || !idStr::Icmp( request, "joinInfoDone" ) ) {
		if ( gui->State( ).GetBool( "join.info.open" ) ) {
			// Outcast has no escape cue and the PC archives omit misc/nomenu.
			if ( session.menuSoundWorld && gui->State( ).GetBool( "join.info.academy" ) ) {
				session.menuSoundWorld->PlayShaderDirectly( escape ? "sound/jk3/interface/esc"
																   : "sound/jk3/interface/button1" );
			}
			gui->HandleNamedEvent( "joinInfoHide" );
		}
		return true;
	}
	return false;
}

static bool Session_ArenaServerInfo( idSessionLocal &session, idUserInterface *gui, idServerScan &servers, int chosen,
									 bool password, bool status ) {
	if ( password ) {
		session.PublishRetainedJoinGame( gui );
		if ( gui->State( ).GetBool( "join.info.available" ) && !gui->State( ).GetBool( "join.info.open" ) ) {
			if ( session.menuSoundWorld ) {
				session.menuSoundWorld->PlayShaderDirectly( gui->State( ).GetBool( "join.info.academy" )
																? "sound/jk3/interface/button1"
																: "sound/jk2/interface/button1" );
			}
			gui->HandleNamedEvent( "joinPasswordShow" );
		}
		return true;
	}
	if ( status ) {
		servers.RequestServerDetails( chosen );
		session.PublishRetainedJoinGame( gui );
		if ( gui->State( ).GetBool( "join.info.available" ) ) {
			const bool opening = !gui->State( ).GetBool( "join.info.open" );
			const bool academy = gui->State( ).GetBool( "join.info.academy" );
			if ( session.menuSoundWorld && ( opening || academy ) ) {
				session.menuSoundWorld->PlayShaderDirectly( academy ? "sound/jk3/interface/button1"
																	: "sound/jk2/interface/button1" );
			}
			if ( opening ) {
				gui->HandleNamedEvent( "joinInfoShow" );
			}
		}
		return true;
	}
	return false;
}

static bool Session_ConfirmArenaJoin( idUserInterface *gui, idServerScan &servers, int chosen,
									  const idStr &retainedJoinAddress ) {
	const netadr_t endpoint = servers[ chosen ].adr;
	const bool	   entered	= gui->State( ).GetBool( "join.info.available" ) &&
							  !gui->State( ).GetBool( "join.password.open" ) &&
							  *gui->State( ).GetString( "join.password" ) &&
							  !retainedJoinAddress.Icmp( gui->State( ).GetString( "join.detail.address" ) ) &&
							  servers[ chosen ].serverInfo.GetBool( "si_usePass" ) &&
							  !idStr::Icmp( servers[ chosen ].serverInfo.GetString( "fs_game" ), "jkx" );
	if ( !Session_ConfirmServerJoin( retainedJoinAddress, entered ) ) {
		return false;
	}
	if ( entered ) {
		idAsyncNetwork::client.QueueJoinPassword( endpoint, gui->State( ).GetString( "join.password" ) );
	}
	gui->HandleNamedEvent( "joinPasswordClear" );
	return true;
}

static void Session_StepArenaFilter( idSessionLocal &session, idUserInterface *gui, idServerScan &servers,
									 bool previous ) {
	if ( gui->State( ).GetBool( "join.classic" ) && !gui->State( ).GetBool( "join.extended" ) &&
		 *gui->State( ).GetString( "join.browser.label0" ) ) {
		// Both joingametypes lists prepend All to their host choices.
		// Preserve the title while filtering, even if the selected row disappears.
		const jkx::hostMode_t current = static_cast<jkx::hostMode_t>( gui->State( ).GetInt( "join.arenaMode" ) );
		const bool			  academy =
			gui->State( ).GetBool( current == jkx::hostMode_t::Automatic ? "join.info.academy" : "join.arenaAcademy" );
		const jkx::hostMode_t last = academy ? jkx::hostMode_t::Capture : jkx::hostMode_t::Ysalamiri;
		jkx::hostMode_t		  next = jkx::NextHostMode( current, academy, false, previous );
		if ( current == jkx::hostMode_t::Automatic ) {
			next = previous ? last : jkx::hostMode_t::Free;
		} else if ( current == ( previous ? jkx::hostMode_t::Free : last ) ) {
			next = jkx::hostMode_t::Automatic;
		}
		Session_SetArenaFilter( session, gui, servers, academy, static_cast<int>( next ) );
	} else {
		gui->SetStateInt( "join.arenaMode", 0 );
		servers.StepGameTypeFilter( previous ? -1 : 1 );
	}
}
