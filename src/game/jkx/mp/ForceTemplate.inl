// Both retail UI_ForceConfigHandle implementations reserve slot zero for Custom.
// Keep the original request when browsing several templates in succession.
static void Cmd_ForcePreset_f( const idCmdArgs &args ) {
	const bool academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	if ( !academy && gameLocal.GameVariant( ) != jkx::gameVariant_t::JK2MP ) {
		return;
	}
	static idStr  custom[ 2 ];
	static idStr  selected[ 2 ];
	idStr		 &previous	= custom[ int( academy ) ];
	idStr		 &last		= selected[ int( academy ) ];
	const idStr	  request	= cvarSystem->GetCVarString( "forcepowers" );
	const idStr	  prefix	= academy ? "jk3mp" : "jk2mp";
	const idDict *templates = gameLocal.FindEntityDefDict( prefix + "_forcecfg", false );
	const idStr	  root		= idStr( "forcecfg/" ) + prefix + "/";
	const char	 *side		= request.Length( ) > 2 && request[ 2 ] == '2' ? "dark" : "light";
	if ( last != request ) {
		previous.Clear( );
		last.Clear( );
	}
	if ( args.Argc( ) == 1 ) {
		gameLocal.Printf( "forcePreset [save|load] <name> or forcePreset custom (forcepowers %s)\n", request.c_str( ) );
		for ( int i = 0; templates && i < templates->GetNumKeyVals( ); ++i ) {
			const idStr &key = templates->GetKeyVal( i )->GetKey( );
			if ( key.Find( "/" ) > 0 ) {
				gameLocal.Printf( "%s\n", key.c_str( ) );
			}
		}
		for ( const char *folder : { "light", "dark" } ) {
			idFileList *files = fileSystem->ListFiles( root + folder, ".fcf", true );
			for ( int i = 0; i < files->GetNumFiles( ); ++i ) {
				idStr name;
				idStr( files->GetFile( i ) ).ExtractFileBase( name );
				gameLocal.Printf( "%s/%s\n", folder, name.c_str( ) );
			}
			fileSystem->FreeFileList( files );
		}
		return;
	}
	if ( args.Argc( ) == 2 && !idStr::Icmp( args.Argv( 1 ), "custom" ) ) {
		if ( !previous.IsEmpty( ) ) {
			cvarSystem->SetCVarString( "forcepowers", previous );
			last.Clear( );
			previous.Clear( );
		}
		return;
	}
	const char *name = args.Argv( 2 );
	if ( args.Argc( ) != 3 || !jkx::ForceTemplateName( name ) ) {
		gameLocal.Printf( "forcePreset [save|load] <name>\n" );
		return;
	}
	if ( !idStr::Icmp( args.Argv( 1 ), "save" ) ) {
		const idStr path = root + side + "/" + name + ".fcf";
		const idStr text = request + "\n";
		if ( !jkx::ValidForceTemplate( request, request.Length( ) ) || request.Length( ) != 22 ||
			 fileSystem->WriteFile( path, text, text.Length( ) ) != text.Length( ) ) {
			gameLocal.Warning( "Cannot save Force preset %s", name );
		}
		return;
	}
	if ( idStr::Icmp( args.Argv( 1 ), "load" ) ) {
		return;
	}
	// Raven retries the opposite side when the selected file is absent.
	for ( int attempt = 0; attempt < 2; ++attempt ) {
		const idStr key = idStr( side ) + "/" + name;
		idStr		value;
		idFileLocal file( fileSystem->OpenFileRead( root + key + ".fcf", false ) );
		if ( static_cast<idFile *>( file ) != NULL ) {
			char	  data[ 25 ];
			const int size = file->Length( );
			if ( size < 22 || size > 24 || file->Read( data, size ) != size ||
				 !jkx::ValidForceTemplate( data, size ) ) {
				break;
			}
			data[ 22 ] = 0;
			value	   = data;
		} else if ( templates ) {
			value = templates->GetString( key );
		}
		if ( jkx::ValidForceTemplate( value, value.Length( ) ) ) {
			if ( last.IsEmpty( ) ) {
				previous = request;
			}
			last = value;
			cvarSystem->SetCVarString( "forcepowers", value );
			return;
		}
		side = side[ 0 ] == 'd' ? "light" : "dark";
	}
	gameLocal.Warning( "Missing or malformed Force preset %s", name );
}
