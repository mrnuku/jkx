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

// Dmap reads a disposable scene in an isolated profile. Capture the ordinary
// exporter transactions in one spool, then close each loose output once.
// The installer and standalone scene command retain their durable commits.
static bool SurveyScene( const idCmdArgs &args, const char *title ) {
	if ( args.Argc( ) < 7 || !cvarSystem->GetCVarBool( "r_hiddenWindow" ) || idStr::Cmp( args.Argv( 3 ), "0" ) ||
		 idStr::Cmp( args.Argv( args.Argc( ) - 1 ), "brush-world" ) ) {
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
		if ( idStr::CheckExtension( path, ".pending" ) || static_cast<idFile *>( existing ) ||
			 !store.Fetch( path, bytes ) ||
			 fileSystem->WriteFile( path, bytes.Num( ) ? static_cast<const void *>( bytes.Ptr( ) ) : "", bytes.Num( ),
									"fs_savepath" ) != bytes.Num( ) ) {
			common->Warning( "jkxQ3Convert: failed survey member %s", path.c_str( ) );
			return false;
		}
	}
	common->Printf( "jkxQ3Convert: staged %d loose survey outputs for %s\n", paths.Num( ), map.c_str( ) );
	return true;
}
