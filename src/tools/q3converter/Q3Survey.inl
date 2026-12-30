// Copyright (C) 2026 JKX
// Compare a second export under the real map name without moving installed
// declarations out from under another engine's startup. Only the converter
// sees the empty output slots. Spool reads and shared dependencies still win.
class surveyStore_t : public sceneStore_t {
	idStr titlePrefix;
	idStr scenePrefix;
	idStr surfaceSuffix;

	bool MatchesStem( const char *path ) const {
		if ( idStr::Icmpn( path, scenePrefix, scenePrefix.Length( ) ) ) {
			return false;
		}
		const char separator = path[ scenePrefix.Length( ) ];
		return separator == '.' || separator == '/' || separator == '_';
	}

public:
	surveyStore_t( const char *title, const char *stem )
		: titlePrefix( title ), scenePrefix( stem ), surfaceSuffix( va( "_%s_", stem ) ) {
	}

	bool Read( const char *path, idFile *&file ) override {
		if ( sceneStore_t::Read( path, file ) ) {
			return true;
		}
		const char *relative = path ? strchr( path, '/' ) : NULL;
		if ( !relative ) {
			return false;
		}
		// Outcast scene captions use the stem directly or after the language.
		if ( titlePrefix == "jk2" ) {
			const char *caption = NULL;
			if ( !idStr::Icmpn( path, "lipsync/", 8 ) ) {
				caption = relative + 1;
			} else if ( !idStr::Icmpn( path, "strings/", 8 ) ) {
				const char *language = strchr( relative + 1, '_' );
				caption				 = language ? language + 1 : NULL;
			}
			if ( caption && MatchesStem( caption ) &&
				 !idStr::Icmpn( caption + scenePrefix.Length( ), "_captions.", 10 ) ) {
				file = NULL;
				return true;
			}
		}
		if ( idStr::Icmpn( relative + 1, titlePrefix, titlePrefix.Length( ) ) ) {
			return false;
		}
		relative += 1 + titlePrefix.Length( );
		if ( *relative != '/' && *relative != '_' ) {
			return false;
		}
		++relative;
		bool local = MatchesStem( relative );
		if ( !idStr::Icmpn( path, "video/", 6 ) && !idStr::Icmpn( relative, "material/", 9 ) ) {
			local = MatchesStem( relative + 9 );
		}
		if ( !local && !idStr::Icmpn( path, "models/", 7 ) ) {
			// A fitted BSP surface carries the original model's path plus
			// the map stem and source surface number.
			const char *suffix = strstr( relative, surfaceSuffix );
			if ( suffix ) {
				suffix += surfaceSuffix.Length( );
				const size_t digits = strspn( suffix, "0123456789" );
				local				= digits && !idStr::Icmp( suffix + digits, ".lwo" );
			}
		}
		file = NULL;
		return local;
	}
};

// An installed loose map outranks fs_savepath in ordinary engine searches.
// Keep dmap on the same transaction as the export, including its material
// inputs. Compiler writes still go to the isolated profile.
class surveyInput_t : public idFileOverlay {
	sceneStore_t &store;
	const idStr	 &map;

public:
	bool opened = false;

	surveyInput_t( sceneStore_t &source, const idStr &name ) : store( source ), map( name ) {
	}

	bool Read( const char *path, idFile *&file ) override {
		if ( !idStr::Icmp( path, map ) ) {
			file   = fileSystem->OpenExplicitFileRead( fileSystem->RelativePathToOSPath( map, "fs_savepath" ) );
			opened = file != NULL;
			return true;
		}
		return store.sceneStore_t::Read( path, file );
	}

	bool Write( const char *, idFile *& ) override {
		return false;
	}

	bool Promote( const char *, const char *, bool & ) override {
		return false;
	}

	bool Remove( const char *, bool & ) override {
		return false;
	}
};

// Dmap reads a disposable scene in an isolated profile. Capture the ordinary
// exporter transactions in one spool, then close each loose output once.
// The installer and standalone scene command retain their durable commits.
static bool SurveyScene( const idCmdArgs &args, const char *title ) {
	// A linked campaign export names its verified destination after the world mode.
	// Leave destination and source validation to the ordinary scene reader.
	int world = args.Argc( ) - 1;
	if ( world >= 9 && !idStr::Cmp( title, "jk2" ) && !idStr::Cmp( args.Argv( world - 1 ), "jk2-next-base" ) ) {
		world -= 2;
	}
	if ( args.Argc( ) < 7 || !cvarSystem->GetCVarBool( "r_hiddenWindow" ) || idStr::Cmp( args.Argv( 3 ), "0" ) ||
		 idStr::Cmp( args.Argv( world ), "brush-world" ) ) {
		return false;
	}
	idCmdArgs scene;
	scene.AppendArg( args.Argv( 0 ) );
	scene.AppendArg( "scene" );
	for ( int i = 2; i < args.Argc( ); ++i ) {
		scene.AppendArg( args.Argv( i ) );
		if ( scene.Argc( ) != i + 1 || idStr::Cmp( scene.Argv( i ), args.Argv( i ) ) ) {
			return false;
		}
	}
	const idStr	 map	 = idStr( "maps/" ) + title + "/" + scene.Argv( 4 ) + ".map";
	const idStr	 scratch = fileSystem->RelativePathToOSPath( "survey.spool", "fs_savepath" );
	surveyStore_t store( title, scene.Argv( 4 ) );
	if ( !store.Begin( scratch ) ) {
		return false;
	}
	{
		idFileOverlayScope capture( store );
		ConvertBspCommand( scene );
	}
	idStrList paths;
	if ( !store.Paths( paths ) || paths.FindIndex( map ) < 0 ) {
		return false;
	}
	// Publish the map last. A failed dependency must never leave a flood seed
	// for the following dmap command to compile.
	idSwap( paths[ paths.FindIndex( map ) ], paths[ paths.Num( ) - 1 ] );
	idList<byte> bytes;
	for ( int i = 0; i < paths.Num( ); ++i ) {
		const idStr &path	= paths[ i ];
		const idStr	 output = fileSystem->RelativePathToOSPath( path, "fs_savepath" );
		idFileLocal	 existing( fileSystem->OpenExplicitFileRead( output ) );
		if ( idStr::CheckExtension( path, ".pending" ) || !store.Fetch( path, bytes ) ) {
			common->Warning( "jkxQ3Convert: invalid survey member %s", path.c_str( ) );
			return false;
		}
		// Several maps may generate the same animation library. Only reuse
		// identical dependencies. A survey must always publish its own map.
		if ( idFile *file = existing ) {
			if ( path == map || !SceneBytesMatch( *file, bytes.Ptr( ), bytes.Num( ) ) ) {
				common->Warning( "jkxQ3Convert: conflicting survey member %s", path.c_str( ) );
				return false;
			}
			continue;
		}
		if ( fileSystem->WriteFile( path, bytes.Num( ) ? static_cast<const void *>( bytes.Ptr( ) ) : "", bytes.Num( ),
									"fs_savepath" ) != bytes.Num( ) ) {
			common->Warning( "jkxQ3Convert: failed survey member %s", path.c_str( ) );
			return false;
		}
	}
	common->Printf( "jkxQ3Convert: staged %d loose survey outputs for %s\n", paths.Num( ), map.c_str( ) );
	if ( !idStr::Cmp( args.Argv( 1 ), "surveyCompile" ) ) {
		surveyInput_t	   inputs( store, map );
		idFileOverlayScope scope( inputs );
		for ( int i = 0; i < paths.Num( ); ++i ) {
			if ( idStr::CheckExtension( paths[ i ], ".mtr" ) )
				declManager->ReloadFile( paths[ i ], true );
		}
		idCmdArgs compile;
		compile.AppendArg( "dmap" );
		compile.AppendArg( "savePath" );
		compile.AppendArg( "shadowOpt" );
		compile.AppendArg( "1" );
		compile.AppendArg( "noAAS" );
		compile.AppendArg( map );
		cmdSystem->BufferCommandArgs( CMD_EXEC_NOW, compile );
		if ( !inputs.opened )
			return false;
		common->Printf( "jkxQ3Convert: compiled survey input %s from fs_savepath\n", map.c_str( ) );
	}
	return true;
}
