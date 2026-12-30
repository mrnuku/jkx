// Copyright (C) 2026 JKX
// Included beside the session's retained save readers. Slot identities
// and descriptions cross the DLL boundary as arguments, never command text.
extern idStr classicSlotLabel;

static idStr Session_ClassicMapKey( idStr path ) {
	path.BackSlashesToSlashes( );
	path.StripFileExtension( );
	if ( !path.Icmpn( "maps/", 5 ) ) {
		path = path.Mid( 5, path.Length( ) - 5 );
	}
	return path;
}

static idStr Session_ClassicMapTitle( const idStr &map ) {
	if ( map.IsEmpty( ) || map.Find( ".." ) >= 0 || map[ 0 ] == '/' || map.Find( ':' ) >= 0 ) {
		return "";
	}
	const idDeclEntityDef *decl =
		static_cast<const idDeclEntityDef *>( declManager->FindType( DECL_MAPDEF, map, false ) );
	if ( decl && *decl->dict.GetString( "jkx_campaign_title" ) ) {
		return decl->dict.GetString( "jkx_campaign_title" );
	}
	// Loose conversions can predate the loading declaration. Only inspect
	// the first entity header, never infer campaign identity from a folder.
	idFile *file = fileSystem->OpenFileRead( va( "maps/%s.map", map.c_str( ) ) );
	if ( !file ) {
		return "";
	}
	char	  header[ 16385 ];
	const int length = file->Read( header, Min( file->Length( ), 16384 ) );
	fileSystem->CloseFile( file );
	if ( length <= 0 ) {
		return "";
	}
	header[ length ] = 0;
	idLexer parser( LEXFL_NOFATALERRORS | LEXFL_NOERRORS | LEXFL_NOWARNINGS | LEXFL_NOSTRINGCONCAT |
					LEXFL_NOSTRINGESCAPECHARS );
	parser.LoadMemory( header, length, "Classic map header" );
	idToken key;
	idToken value;
	if ( parser.CheckTokenString( "Version" ) && !parser.ReadToken( &value ) ) {
		return "";
	}
	if ( !parser.CheckTokenString( "{" ) ) {
		return "";
	}
	idStr title;
	bool  world = false;
	while ( parser.ReadToken( &key ) && key.type == TT_STRING && parser.ReadToken( &value ) &&
			value.type == TT_STRING ) {
		if ( !key.Icmp( "classname" ) ) {
			world = !value.Icmp( "worldspawn" );
		}
		if ( !key.Icmp( "title" ) ) {
			title = value;
		}
		if ( world && !title.IsEmpty( ) ) {
			return title;
		}
	}
	return "";
}

static void Session_ClassicSlotReply( const char *action ) {
	idCmdArgs reply;
	reply.AppendArg( "classicControls" );
	reply.AppendArg( action );
	cmdSystem->BufferCommandArgs( CMD_EXEC_NOW, reply );
}

static idStr Session_ClassicSlotStamp( const idStr &slot, ID_TIME_T time ) {
	// Only operate on the writable profile's own file. Two saves can
	// share a filesystem second, so also identify the payload by length
	// and its final word (the integrity checksum on current saves).
	const idStr path = fileSystem->RelativePathToOSPath( va( "savegames/%s.save", slot.c_str( ) ), "fs_savepath" );
	idFile	   *file = fileSystem->OpenExplicitFileRead( path );
	if ( !file ) {
		return "";
	}
	const int	 length = file->Length( );
	unsigned int tail	= 0;
	const bool	 valid	= file->Timestamp( ) == time && length >= 4 && file->Seek( length - 4, FS_SEEK_SET ) == 0 &&
						  file->ReadUnsignedInt( tail ) == 4;
	fileSystem->CloseFile( file );
	return valid ? va( "%lld:%d:%08x", static_cast<long long>( time ), length, tail ) : "";
}

static bool Session_ClassicSlotCurrent( const idStr &slot, const idDict &stamps ) {
	const idStr expected = stamps.GetString( slot );
	if ( expected.IsEmpty( ) ) {
		return false;
	}
	ID_TIME_T stamp = 0;
	if ( fileSystem->ReadFile( va( "savegames/%s.save", slot.c_str( ) ), NULL, &stamp ) < 0 ) {
		return false;
	}
	return expected == Session_ClassicSlotStamp( slot, stamp );
}

static void Session_ClassicWriteSave( const char *description, const idStr &slot ) {
	idStr label = description;
	label.StripTrailingWhitespace( );
	if ( slot.IsEmpty( ) || label.Length( ) > 255 || !classicSlotLabel.IsEmpty( ) ) {
		return;
	}
	for ( int i = 0; i < label.Length( ); ++i ) {
		if ( static_cast<unsigned char>( label[ i ] ) < 32 || label[ i ] == 127 ) {
			return;
		}
	}
	bool saved;
	{
		struct clearLabel_t {
			~clearLabel_t( ) {
				classicSlotLabel.Clear( );
			}
		} clear;

		classicSlotLabel = label;
		saved			 = sessLocal.SaveGame( slot, ST_REGULAR );
	}
	if ( saved ) {
		Session_ClassicSlotReply( "finished" );
	}
}

void Session_ClassicSlots( const idCmdArgs &args ) {
	if ( !game || !sessLocal.IsMapSpawned( ) || sessLocal.IsMultiplayer( ) || sessLocal.GetActiveGUI( ) ||
		 idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" ) ||
		 !cvarSystem->GetCVarInteger( "ui_classicControls" ) ) {
		return;
	}
	const idStr	  current  = Session_ClassicMapKey( sessLocal.GetCurrentMapName( ) );
	const idDict *world	   = gameEdit ? gameEdit->EntityGetSpawnArgs( gameEdit->FindEntity( "world" ) ) : NULL;
	const idStr	  declared = Session_ClassicMapTitle( current );
	const idStr	  title	   = world && !idStr::Icmp( world->GetString( "classname" ), "worldspawn" )
								 ? world->GetString( "title", declared.c_str( ) )
								 : declared.c_str( );
	if ( title.Icmp( "jk2" ) && title.Icmp( "jk3" ) ) {
		return;
	}
	const char *action = args.Argv( 1 );
	if ( !idStr::Icmp( action, "save" ) && args.Argc( ) == 3 ) {
		// CreateNextSaveName always takes the first free campaign number.
		// A repeated description never implicitly overwrites another save.
		if ( sessLocal.FinishPendingSave( true ) ) {
			Session_ClassicWriteSave( args.Argv( 2 ),
									  Session_CampaignSaveSuggestion( sessLocal.GetCurrentMapName( ) ) );
		}
		return;
	}
	const bool overwrite = !idStr::Icmp( action, "overwrite" );
	const bool list	  = !idStr::Icmp( action, "list" );
	const bool remove = !idStr::Icmp( action, "delete" );
	const bool resume = !idStr::Icmp( action, "resume" );
	if ( overwrite ) {
		if ( args.Argc( ) != 5 || !sessLocal.FinishPendingSave( true ) ) {
			return;
		}
	} else if ( list ? args.Argc( ) != 2
					 : args.Argc( ) != 4 || ( !resume && !remove && idStr::Icmp( action, "load" ) ) ) {
		return;
	}

	idDict			   titles;
	idStrList		   slots;
	idList<fileTIME_T> times;
	sessLocal.GetSaveGameList( slots, times );
	for ( int i = 0; i < times.Num( ); ++i ) {
		const idStr &slot = slots[ times[ i ].index ];
		if ( !list && slot.Cmp( args.Argv( 2 ) ) ) {
			continue;
		}
		idStr map;
		if ( !Session_MenuReadSaveGameHeader( slot, NULL, &map ) ) {
			continue;
		}
		// Both campaigns share savegames/. Resolve each distinct map once.
		map = Session_ClassicMapKey( map );
		if ( !titles.FindKey( map ) ) {
			titles.Set( map, map.Icmp( current ) ? Session_ClassicMapTitle( map ) : title );
		}
		if ( map.IsEmpty( ) || title.Icmp( titles.GetString( map ) ) ) {
			continue;
		}
		const idStr stamp = Session_ClassicSlotStamp( slot, times[ i ].timeStamp );
		if ( stamp.IsEmpty( ) ) {
			continue;
		}
		sessionMenuSaveDescription_t description;
		const bool					 described = Session_MenuReadSaveDescription( slot, description );
		const bool automatic = described && ( description.noOverwrite || !description.screenshot.IsEmpty( ) );
		if ( !list ) {
			if ( stamp.Cmp( args.Argv( 3 ) ) || automatic != resume ) {
				break;
			}
			if ( overwrite ) {
				// SaveGame scrubs its filename. Reject an imported name that
				// would resolve to a different file than the one confirmed.
				idStr target = slot;
				sessLocal.ScrubSaveGameFileName( target );
				if ( !described || target.Cmp( slot ) ) {
					break;
				}
				Session_ClassicWriteSave( args.Argv( 4 ), slot );
				return;
			}
			if ( remove ) {
				if ( described && sessLocal.DeleteGameLocal( slot, true ) ) {
					const idStr path =
						fileSystem->RelativePathToOSPath( va( "savegames/%s.save", slot.c_str( ) ), "fs_savepath" );
					if ( idFile *remaining = fileSystem->OpenExplicitFileRead( path ) ) {
						fileSystem->CloseFile( remaining );
						common->Warning( "Classic save slot '%s' still exists after deletion", slot.c_str( ) );
					}
				}
				break;
			}
			// Loading unloads the current map. Leave the game command
			// callback before restoring, including when hosting locally.
			idCmdArgs load;
			load.AppendArg( "loadGame" );
			// loadGame treats the bare word "quick" as the latest quicksave.
			// Use the file extension to select that literal slot instead.
			load.AppendArg( slot.Icmp( "quick" ) ? slot : slot + ".save" );
			Session_ClassicSlotReply( "finished" );
			cmdSystem->BufferCommandArgs( CMD_EXEC_APPEND, load );
			return;
		}

		idStr name, location, date, time, leaf;
		Session_RetainedSaveLabel( slot, description, described, name, location );
		Session_RetainedSaveStamp( times[ i ].timeStamp, date, time );
		if ( !time.IsEmpty( ) ) {
			date += " ";
			date += time;
		}
		map.ExtractFileBase( leaf );
		leaf.ToLower( );
		idCmdArgs reply;
		reply.AppendArg( "classicControls" );
		reply.AppendArg( "slot" );
		reply.AppendArg( slot );
		reply.AppendArg( name.IsEmpty( ) ? slot : name );
		reply.AppendArg( date );
		reply.AppendArg( Session_RetainedSaveShot( slot, description, described, "" ) );
		reply.AppendArg( automatic ? "1" : "0" );
		reply.AppendArg( stamp );
		reply.AppendArg( location );
		reply.AppendArg( leaf );
		cmdSystem->BufferCommandArgs( CMD_EXEC_NOW, reply );
	}
	if ( !list ) {
		Session_ClassicSlotReply( "refresh" );
	}
}
