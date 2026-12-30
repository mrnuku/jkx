// Copyright (C) 2026 JKX
static void Session_InitArenaHost( idUserInterface *page ) {
	page->SetStateInt( "create.host.filter", 0 );
	if ( page->State( ).GetBool( "create.solo" ) ) {
		for ( int i = 0; i < 8; ++i ) {
			page->SetStateString( va( "create.soloLabel%d", i ),
								  common->GetLanguageDict( )->GetString( va( "#str_%d", 91211300 + i ) ) );
		}
	}
}

static void Session_CheckArenaName( idUserInterface *page ) {
	if ( page->State( ).GetBool( "create.draft.numeric" ) && page->State( ).GetBool( "create.draft.academy" ) ) {
		CheckServerNameJK3( );
		page->SetStateString( "create.name", cvarSystem->GetCVarString( "si_name" ) );
	}
}

static void Session_CheckArenaFilter( idUserInterface *gui ) {
	if ( gui->State( ).GetBool( "create.extended" ) ||
		 idStr::Icmp( cvarSystem->GetCVarString( "cg_hudStyle" ), "classic" ) ) {
		gui->SetStateInt( "create.host.filter", 0 );
	}
}

static bool Session_ArenaMapFallback( bool retainedCreateMapAllModes ) {
	return retainedCreateMapAllModes || idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" );
}

static bool Session_MatchesArenaTitle( const idDict *dict, int title ) {
	return dict && dict->FindKey( "arenaOrder" ) &&
		   !idStr::Icmp( dict->GetString( "title" ), title == 3 ? "jk3" : "jk2" );
}

static bool Session_ClassicHostMap( idUserInterface *gui, const char *map ) {
	const int title = Session_ClassicArenaTitle( );
	if ( !title || gui->State( ).GetBool( "create.extended" ) ) {
		return true;
	}
	for ( int i = 0; i < fileSystem->GetNumMaps( ); ++i ) {
		const idDict *decl = fileSystem->GetMapDecl( i );
		if ( Session_MatchesArenaTitle( decl, title ) && !idStr::Icmp( decl->GetString( "path" ), map ) ) {
			return true;
		}
	}
	return false;
}

static bool Session_AllowArenaMap( idUserInterface *gui, const idDict *dict, int pass ) {
	const int title = Session_ClassicArenaTitle( );
	if ( title && !gui->State( ).GetBool( "create.extended" ) && !Session_MatchesArenaTitle( dict, title ) ) {
		return false;
	}
	if ( gui->State( ).GetBool( "create.solo" ) &&
		 ( !dict || !dict->FindKey( "arenaOrder" ) || dict->GetBool( "Siege" ) ||
		   idStr::Icmp( dict->GetString( "title" ), "jk3" ) ) ) {
		return false;
	}
	const jkx::hostMode_t filter = static_cast<jkx::hostMode_t>( gui->State( ).GetInt( "create.host.filter" ) );
	if ( pass == 0 && filter != jkx::hostMode_t::Automatic && !gui->State( ).GetBool( "create.extended" ) ) {
		// UI_MapCountByGameType uses FFA maps for Team, Holocron and Master.
		// Both Duel choices share Academy's Duel map set.
		if ( !Session_MatchesArenaTitle( dict, gui->State( ).GetBool( "create.host.outcast" ) ? 2 : 3 ) ||
			 dict->GetBool( "Siege" ) != ( filter == jkx::hostMode_t::Siege ) ||
			 ( filter == jkx::hostMode_t::Ysalamiri && !dict->GetBool( "CTY" ) ) ) {
			return false;
		}
	}
	return true;
}

static void Session_AppendArenaMap( idList<int> &allMaps, int i, const idDict *dict ) {
	// UI_LoadArenas preserves file order through the type filter.
	// Declarations may load in PK4 order. Only reorder the seats
	// belonging to this title, leaving other games in place.
	int seat = allMaps.Num( );
	allMaps.Append( i );
	if ( !dict->FindKey( "arenaOrder" ) ) {
		return;
	}
	const int	order = dict->GetInt( "arenaOrder" );
	const idStr title = dict->GetString( "title" );
	for ( int j = seat - 1; j >= 0; --j ) {
		const idDict *other = fileSystem->GetMapDecl( allMaps[ j ] );
		if ( !other->FindKey( "arenaOrder" ) || title.Icmp( other->GetString( "title" ) ) ) {
			continue;
		}
		if ( other->GetInt( "arenaOrder" ) <= order ) {
			break;
		}
		allMaps[ seat ] = allMaps[ j ];
		seat			= j;
	}
	allMaps[ seat ] = i;
}

static const char *Session_ArenaMapTitle( const idDict *dict ) {
	if ( dict->FindKey( "arenaOrder" ) && !idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" ) ) {
		return dict->GetString( "title" );
	}
	return "";
}

static void Session_PublishArenaMovie( idUserInterface *gui, const idDict *preview ) {
	// UI_STARTMAPCINEMATIC keeps the levelshot underneath the silent loop.
	// Only the selected local arena supplies a media path, never a server string.
	idStr movie;
	if ( preview && preview->FindKey( "arenaOrder" ) ) {
		const char *title	= preview->GetString( "title" );
		const char *path	= preview->GetString( "path" );
		const bool	academy = !idStr::Cmp( title, "jk3" );
		if ( ( academy || !idStr::Cmp( title, "jk2" ) ) && !idStr::Cmpn( path, title, 3 ) && path[ 3 ] == '/' &&
			 path[ 4 ] && strspn( path + 4, "abcdefghijklmnopqrstuvwxyz0123456789_-" ) == strlen( path + 4 ) ) {
			const char *candidate = va( "video/%s/%s%s.roq", title, academy ? "mp/" : "", path + 4 );
			if ( fileSystem->ReadFile( candidate, NULL ) > 0 ) {
				movie = candidate;
			}
		}
	}
	gui->SetStateString( "create.movie", movie.c_str( ) );
}

static bool Session_ArenaSoloExit( idSessionLocal &session, idUserInterface *gui, const char *request ) {
	if ( !idStr::Icmp( request, "createSoloExit" ) && gui->State( ).GetBool( "create.solo" ) &&
		 session.guiRetainedMpPage ) {
		session.guiRetainedMpPage->SetStateBool( "play.leaving", true );
		session.BeginRetainedSubpage( gui, false, RETAINED_SUBPAGE_CREATE_SERVER );
		return true;
	}
	return false;
}

static bool Session_ArenaDraftRequest( idSessionLocal &session, idUserInterface *gui, const char *request,
									   int &modeStep ) {
	static const char *const verbs[] = { "jkHostMode", "jkBot" };
	int						 field, option;
	if ( Session_RetainedValueRequest( request, verbs, 2, field, option ) ) {
		if ( option < 0 || !gui->State( ).GetBool( "create.draft.numeric" ) ||
			 gui->State( ).GetBool( "create.extended" ) ) {
			return true;
		}
		if ( field == 0 ) {
			const bool academy = gui->State( ).GetBool( "create.draft.academy" );
			modeStep		   = ArenaModeChoices( gui, academy, false, option );
			return modeStep <= 0 || modeStep == gui->State( ).GetInt( "create.host.mode" );
		}
		const int slot = gui->State( ).GetInt( "create.botSlot" );
		if ( slot >= 1 && slot <= 16 && gui->State( ).GetBool( "create.botOpen" ) && option >= 1 &&
			 option <= gui->State( ).GetInt( "create.botCount" ) ) {
			PublishArenaSlots( gui, slot, option );
			gui->HandleNamedEvent( "jkBotDone" );
			gui->StateChanged( common->GetPresentationTime( ) );
		}
		return true;
	}
	if ( !idStr::Icmp( request, "createQuickEscape" ) ) {
		if ( session.menuSoundWorld && gui->State( ).GetBool( "create.draft" ) &&
			 gui->State( ).GetBool( "create.draft.academy" ) ) {
			session.menuSoundWorld->PlayShaderDirectly( "sound/jk3/interface/esc" );
		}
		return true;
	}
	const bool arenaButton = !idStr::Icmp( request, "createArenaButton" );
	const int  hostStep	   = !idStr::Icmp( request, "createDraft" ) && gui->State( ).GetBool( "create.draft.numeric" )
								 ? gui->State( ).GetInt( "create.slot" )
								 : 0;
	if ( hostStep == 45 || hostStep == -45 ) {
		modeStep = hostStep;
		return false;
	}
	if ( arenaButton || !idStr::Icmp( request, "createDraft" ) ) {
		if ( session.menuSoundWorld && gui->State( ).GetBool( "create.draft" ) ) {
			session.menuSoundWorld->PlayShaderDirectly( gui->State( ).GetBool( "create.draft.academy" )
															? "sound/jk3/interface/button1"
															: "sound/jk2/interface/button1" );
		}
		if ( arenaButton ) {
			return true;
		}
		const int slot = gui->State( ).GetInt( "create.slot" );
		if ( ( slot >= 17 && slot <= 36 ) || ( slot >= 38 && slot <= 44 ) || slot == -17 || slot == -23 ||
			 slot == -26 || slot == -28 ) {
			PublishArenaSlots( gui, slot );
			if ( slot == 35 && gui->State( ).GetBool( "create.draft.passwordAvailable" ) ) {
				// Both Raven host menus cap their game password at eight. Stock keeps its own limit.
				const idStr password = Session_RetainedCreateText( gui, "create.password", 8 );
				cvarSystem->SetCVarString( "g_password", password.c_str( ),
										   Session_RetainedCreateArchiveFlags( "g_password" ) );
				cvarSystem->SetCVarBool( "si_usePass", !password.IsEmpty( ) );
			}
			session.PublishRetainedCreateServer( gui );
		} else if ( slot && slot >= -16 && slot <= 16 ) {
			PublishArenaSlots( gui, slot );
			gui->StateChanged( common->GetPresentationTime( ) );
		}
		return true;
	}
	return false;
}

static void Session_SetArenaHostText( idUserInterface *gui, const retainedCreateText_t &field ) {
	const bool	host = !idStr::Icmp( field.cvar, "si_name" ) && gui->State( ).GetBool( "create.draft.numeric" ) &&
					   !gui->State( ).GetBool( "create.extended" );
	const idStr text = Session_RetainedCreateText( gui, field.state, host ? 32 : field.limit );
	cvarSystem->SetCVarString( field.cvar, text.c_str( ), Session_RetainedCreateArchiveFlags( field.cvar ) );
	if ( host && gui->State( ).GetBool( "create.draft.academy" ) ) {
		CheckServerNameJK3( );
	}
}

static void Session_StepArenaMode( idSessionLocal &session, idUserInterface *gui, int hostStep, int &value ) {
	if ( hostStep ) {
		const bool			  academy = gui->State( ).GetBool( "create.draft.academy" );
		const jkx::hostMode_t current = static_cast<jkx::hostMode_t>( gui->State( ).GetInt( "create.host.mode" ) );
		const jkx::hostMode_t next =
			hostStep == 45 || hostStep == -45
				? jkx::NextHostMode( current, academy, gui->State( ).GetBool( "create.solo" ), hostStep < 0 )
				: static_cast<jkx::hostMode_t>( hostStep );
		value = jkx::HostGameType( next );
		gui->SetStateInt( "create.host.filter", static_cast<int>( next ) );
		gui->SetStateBool( "create.host.outcast", !academy );
		cvarSystem->SetCVarInteger( "si_jkRules", next == jkx::hostMode_t::Master	  ? 2
												  : next == jkx::hostMode_t::Holocron ? 1
																					  : 0 );
		cvarSystem->SetCVarBool( "si_jkCTY", next == jkx::hostMode_t::Ysalamiri );
		cvarSystem->SetCVarBool( "si_powerDuel", next == jkx::hostMode_t::PowerDuel );
		if ( value == 6 ) {
			const int minimum = next == jkx::hostMode_t::PowerDuel ? 3 : 2;
			if ( cvarSystem->GetCVarInteger( "si_maxPlayers" ) < minimum ) {
				cvarSystem->SetCVarInteger( "si_maxPlayers", minimum, CVAR_ARCHIVE );
			}
		}
		if ( session.menuSoundWorld ) {
			session.menuSoundWorld->PlayShaderDirectly( academy ? "sound/jk3/interface/button1"
																: "sound/jk2/interface/button1" );
		}
		// Reset FEEDER_ALLMAPS even when two choices share a Q4 type.
		session.retainedCreateMapAllModes = false;
		session.retainedCreateMapSearch.Clear( );
		cvarSystem->SetCVarString( "si_map", "", CVAR_ARCHIVE );
	} else {
		gui->SetStateInt( "create.host.filter", 0 );
	}
}

static void Session_ResetArenaMap( idSessionLocal &session, int value ) {
	// Both Raven UI_NetGameType_HandleKey implementations reset FEEDER_ALLMAPS
	// to row zero. Keep that row in the chosen title when both are installed.
	// An explicit search or All Modes view keeps its own selection.
	if ( value != Session_RetainedCreateGameType( ) && !session.retainedCreateMapAllModes &&
		 session.retainedCreateMapSearch.IsEmpty( ) && !idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" ) &&
		 session.retainedCreateMapSelected >= 0 &&
		 session.retainedCreateMapSelected < session.retainedCreateMaps.Num( ) ) {
		const idDict *selected =
			fileSystem->GetMapDecl( session.retainedCreateMaps[ session.retainedCreateMapSelected ] );
		if ( selected && selected->FindKey( "arenaOrder" ) ) {
			const idStr title = selected->GetString( "title" );
			idStr		first;
			int			order = 0;
			const int	count = fileSystem->GetNumMaps( );
			for ( int i = 0; i < count; ++i ) {
				const idDict *map = fileSystem->GetMapDecl( i );
				if ( map && map->FindKey( "arenaOrder" ) && !title.Icmp( map->GetString( "title" ) ) &&
					 ( first.IsEmpty( ) || map->GetInt( "arenaOrder" ) < order ) &&
					 MapSupportsStartServerGameType( map, RETAINED_CREATE_GAMETYPES[ value ] ) ) {
					first = map->GetString( "path" );
					order = map->GetInt( "arenaOrder" );
				}
			}
			if ( !first.IsEmpty( ) ) {
				cvarSystem->SetCVarString( "si_map", first.c_str( ), CVAR_ARCHIVE );
			}
		}
	}
}
