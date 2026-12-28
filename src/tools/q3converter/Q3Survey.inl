// Copyright (C) 2026 JKX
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
	sceneStore_t store;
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
