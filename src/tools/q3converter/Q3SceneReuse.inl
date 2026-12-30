// Copyright (C) 2026 JKX
// Restore the scene *before* common assets are merged. A fitted, folded or
// discarded member cannot stand in for its original input. In that case run
// the scene again and let the normal publication transaction verify it.
bool sceneStore_t::BeginReuse( const char *base, const idStrList &sources, const char *title,
							   const productIndex_t &index ) {
	idCrypto::SHA256Stream stream;
	FingerprintText( stream, "jkx.scene.restore.1" );
	for ( int i = 0; i < sources.Num( ); ++i ) {
		idStr digest;
		if ( !PublicationHash( idStr( base ) + "/" + sources[ i ], digest ) || !CacheHex( digest ) ) {
			return false;
		}
		FingerprintText( stream, digest );
	}
	for ( const productHandler_t &handler : handlerVersions ) {
		if ( handler.family != productFamily_t::SCENE && handler.family != productFamily_t::COMPILED &&
			 handler.family != productFamily_t::PBR ) {
			FingerprintText( stream, handler.name );
			FingerprintNumber( stream, handler.version );
		}
	}
	FingerprintNumber( stream, CampaignVersion( title ) );
	FingerprintNumber( stream, mapBankVersion );
	FingerprintNumber( stream, commonBankVersion );
	inputKey		 = FinishFingerprint( stream );
	const idStr leaf = idStr( "maps_" ) + title + ".pk4";
	if ( !index.keys.FindKey( leaf ) || index.Damaged( leaf ) ) {
		return true;
	}
	const idStr path = ProductOSPath( leaf );
	idFileLocal file( fileSystem->OpenExplicitFileRead( path ) );
	return static_cast<idFile *>( file ) && previous.Open( path, file->Length( ) );
}

bool sceneStore_t::RestoreScene( const char *recipe, bool &restored ) {
	restored = false;
	if ( inputKey.IsEmpty( ) ) {
		return true;
	}
	const mapEntry_t *map = FindInstalledMap( scene );
	if ( !map ) {
		return false;
	}
	const idStr settings = SceneSettings( *map );
	if ( settings.IsEmpty( ) ) {
		return false;
	}
	idCrypto::SHA256Stream stream;
	FingerprintText( stream, inputKey );
	FingerprintText( stream, recipe );
	FingerprintText( stream, scene );
	FingerprintText( stream, settings );
	FingerprintNumber( stream, HandlerVersion( map->options ) );
	sceneKey					 = FinishFingerprint( stream );
	conversionContext_t &context = ConversionContext( );
	context.sceneBindings.Clear( );
	if ( !previous.IsValid( ) ) {
		return true;
	}
	const idStr	 stem	 = idStr( "maps/" ) + scene;
	const int	 receipt = previous.Find( stem + ".rules.sha256" );
	idList<byte> bytes;
	if ( receipt < 0 || !previous.Read( receipt, bytes, 8 * 1024 * 1024 ) || !bytes.Num( ) ) {
		return true;
	}
	bytes.Append( 0 );
	idLexer lexer( LEXFL_ONLYSTRINGS | LEXFL_NOERRORS | LEXFL_NOWARNINGS | LEXFL_NOSTRINGCONCAT );
	idToken token;
	if ( !lexer.LoadMemory( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, scene ) ||
		 !lexer.CheckTokenString( "compile" ) || !lexer.ReadToken( &token ) || !lexer.CheckTokenString( "reuse" ) ||
		 !lexer.CheckTokenString( sceneKey ) ) {
		return true;
	}
	idStrList	 paths;
	idList<int>	 ordinals;
	idDict		 bindings;
	idList<byte> member;
	// Validate the entire list before mutating the current scene or its media.
	while ( !lexer.CheckTokenString( "jkx.maprules.1" ) ) {
		idToken hash;
		idToken path;
		if ( !lexer.ReadToken( &token ) || !lexer.ReadToken( &hash ) || !lexer.ReadToken( &path ) ) {
			return true;
		}
		if ( token == "media" ) {
			const int number = atoi( hash );
			if ( !context.media || !number || number < -context.media->members.Num( ) ||
				 number > context.media->members.Num( ) || context.media->members[ abs( number ) - 1 ].path != path ) {
				return true;
			}
			bindings.SetInt( path, number );
			continue;
		}
		const int ordinal = previous.Find( path );
		if ( token != "member" || ordinal < 0 || Find( path ) >= 0 || !previous.Read( ordinal, member, maxMember ) ) {
			return true;
		}
		char digest[ 65 ];
		HashSourceBytes( member, digest );
		if ( hash != digest ) {
			return true;
		}
		paths.Append( path );
		ordinals.Append( ordinal );
	}
	if ( paths.FindIndex( stem + ".map" ) < 0 ) {
		return true;
	}
	for ( int i = 0; i < paths.Num( ); ++i ) {
		if ( !previous.Read( ordinals[ i ], member, maxMember ) ||
			 !Store( paths[ i ], member.Ptr( ), member.Num( ) ) ) {
			return false;
		}
	}
	for ( int i = 0; i < bindings.GetNumKeyVals( ); ++i ) {
		const idStr &name	= bindings.GetKeyVal( i )->GetKey( );
		const int	 number = bindings.GetInt( name );
		idDict		&table	= number > 0 ? context.installedImages : context.installedSounds;
		table.SetInt( name, abs( number ) - 1 );
	}
	const char *text  = reinterpret_cast<const char *>( bytes.Ptr( ) );
	const char *begin = strstr( text, "\nreuse " );
	const char *end	  = strstr( text, "\njkx.maprules.1\n" );
	if ( !begin || !end || end <= begin ) {
		return false;
	}
	idStr record;
	record.Append( begin + 1, int( end - begin ) );
	records.Set( scene, record );
	restored = true;
	common->Printf( "jkxQ3Convert: restored %s from %d verified map members\n", scene.c_str( ), paths.Num( ) );
	return true;
}

bool sceneStore_t::RecordScene( ) {
	if ( inputKey.IsEmpty( ) ) {
		return true;
	}
	idStrList paths;
	if ( !Paths( paths, scene ) ) {
		return false;
	}
	idStr		 record = idStr( "reuse " ) + sceneKey + "\n";
	idList<byte> bytes;
	for ( int i = 0; i < paths.Num( ); ++i ) {
		if ( !Fetch( paths[ i ], bytes ) ) {
			return false;
		}
		char digest[ 65 ];
		HashSourceBytes( bytes, digest );
		record += va( "member %s \"%s\"\n", digest, paths[ i ].c_str( ) );
	}
	const idDict &bindings = ConversionContext( ).sceneBindings;
	for ( int i = 0; i < bindings.GetNumKeyVals( ); ++i ) {
		const idKeyValue *entry = bindings.GetKeyVal( i );
		record += va( "media %s \"%s\"\n", entry->GetValue( ).c_str( ), entry->GetKey( ).c_str( ) );
	}
	records.Set( scene, record );
	return true;
}
