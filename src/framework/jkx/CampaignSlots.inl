// Copyright (C) 2026 JKX
static constexpr int Session_SaveOrdinal( const char *suffix ) {
	return suffix[ 0 ] >= '0' && suffix[ 0 ] <= '9' && suffix[ 1 ] >= '0' && suffix[ 1 ] <= '9' && suffix[ 2 ] == '.'
			   ? 10 * ( suffix[ 0 ] - '0' ) + ( suffix[ 1 ] - '0' )
			   : -1;
}

static_assert( Session_SaveOrdinal( "00.save" ) == 0 && Session_SaveOrdinal( "99.save.prev" ) == 99 );
static_assert( Session_SaveOrdinal( "1.save" ) == -1 && Session_SaveOrdinal( "001.save" ) == -1 );

static idStr Session_NextCampaignSlot( const char *prefix, const idStrList &files ) {
	bool	  used[ 100 ] = { };
	const int length	  = static_cast<int>( strlen( prefix ) );
	for ( int i = 0; i < files.Num( ); ++i ) {
		const char *name = files[ i ].c_str( );
		if ( !idStr::Icmpn( name, prefix, length ) ) {
			const int index = Session_SaveOrdinal( name + length );
			if ( index >= 0 ) {
				used[ index ] = true;
			}
		}
	}
	for ( int i = 0; i < 100; ++i ) {
		if ( !used[ i ] ) {
			return va( "%s%02d", prefix, i );
		}
	}
	return "";
}

// Raven's CreateNextSaveName supplies the first unused number. Keep the
// native editable field and overwrite prompt, including when all 100 exist.
static idStr Session_CampaignSaveSuggestion( const char *map ) {
	idStr path = map;
	path.BackSlashesToSlashes( );
	path.StripFileExtension( );
	if ( !path.Icmpn( "maps/", 5 ) ) {
		path = path.Mid( 5, path.Length( ) - 5 );
	}
	if ( path.IsEmpty( ) ) {
		return "";
	}
	const idDeclEntityDef *def =
		static_cast<const idDeclEntityDef *>( declManager->FindType( DECL_MAPDEF, path, false ) );
	const char *title = def ? def->dict.GetString( "jkx_campaign_title" ) : "";
	// Older conversions have no loading declaration. Read the live world,
	// never the player's override or a guessed title from the map path.
	if ( gameEdit && !idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" ) ) {
		const idDict *world = gameEdit->EntityGetSpawnArgs( gameEdit->FindEntity( "world" ) );
		if ( world && !idStr::Icmp( world->GetString( "classname" ), "worldspawn" ) ) {
			title = world->GetString( "title", title );
		}
	}
	const char *prefix = !idStr::Icmp( title, "jk2" ) ? "jkii" : !idStr::Icmp( title, "jk3" ) ? "jedi_" : NULL;
	if ( !prefix ) {
		return "";
	}
	// The displayed list omits damaged files and other campaigns. Also
	// reserve any interrupted write's sidecars and recovery copies.
	const char *gameDir	  = cvarSystem->GetCVarString( "fs_game" );
	idFileList *files	  = fileSystem->ListFiles( "savegames", ".save|.jpg|.tga|.txt|.prev|.tmp", false, false,
												   *gameDir ? gameDir : NULL );
	const idStr suggested = Session_NextCampaignSlot( prefix, files->GetList( ) );
	fileSystem->FreeFileList( files );
	return suggested;
}

void idSessionLocal::SuggestCampaignSaveName( ) {
	if ( mapSpawned && !IsMultiplayer( ) ) {
		const idStr suggested = Session_CampaignSaveSuggestion( mapSpawnData.serverInfo.GetString( "si_map" ) );
		if ( !suggested.IsEmpty( ) ) {
			guiActive->SetStateString( "saveGameName", suggested );
		}
	}
}

#ifndef ID_DEDICATED
static void Session_ResetLoadTitle( idUserInterface *page, idUserInterface *home ) {
	// A failed restore can rebuild the entire menu. Select the campaign
	// before scanning the directory, even when there was no button press.
	// The same browser is also used by pause and multiplayer.
	int title = 0;
	if ( home && home->State( ).GetBool( "jedi.active" ) ) {
		const jkx::home_t selected = jkx::ParseHome( home->State( ).GetString( "jedi.variant" ) );
		if ( !selected.multiplayer ) {
			title = selected.title;
		}
	}
	page->SetStateInt( "jk.load", title );
}

static int Session_LoadTitle( idUserInterface *page ) {
	return page->State( ).GetInt( "jk.load" );
}

static bool Session_CampaignBrowser( int title ) {
	return title == 2 || title == 3;
}

static const char *Session_SlotFocus( idUserInterface *gui, int row ) {
	return va( Session_LoadTitle( gui ) ? "jk-slot-%d" : "row-%d", row );
}
#endif
