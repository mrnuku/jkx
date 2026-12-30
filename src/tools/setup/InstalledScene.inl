// Copyright (C) 2026 JKX
// The catalog describes retail export. A compiled scene instead consumes
// mounted products, including the parent scene's assets for a derived map.
static const Recipe *SceneDependencies( const q3converter::mapEntry_t &map ) {
	if ( !LoadCatalog( ) ) {
		return NULL;
	}
	const char *source = map.derived ? map.source : map.id;
	if ( outcastSetup.name == source ) {
		return &outcastSetup;
	}
	return Lookup( source );
}

static bool CompiledOutput( const idStr &name ) {
	return idStr::CheckExtension( name, ".proc" ) || idStr::CheckExtension( name, ".cm" ) ||
		   idStr::CheckExtension( name, ".aas32" );
}

// Inspect the same winning file the game will open. Searching just the PK4s
// would hide a loose override, and a size check alone accepts another install.
static bool InstalledInput( const idStr &root, const idDict &inputs, const idStr &scene, const idStr &path,
							bool sceneOnly ) {
	idFile	   *source = fileSystem->OpenFileRead( path, false );
	idFileLocal file( source );
	if ( !source || source->Length( ) <= 0 ) {
		return false;
	}
	idStr origin = source->GetFullPath( );
	origin.BackSlashesToSlashes( );
	const int separator = origin.Find( '/', root.Length( ) );
	if ( separator <= root.Length( ) || origin.Mid( separator + 1, origin.Length( ) ) != path ) {
		return false;
	}
#ifdef _WIN32
	if ( origin.Icmpn( root, root.Length( ) ) ) {
#else
	if ( origin.Cmpn( root, root.Length( ) ) ) {
#endif
		return false;
	}
	const idStr leaf = origin.Mid( root.Length( ), separator - root.Length( ) );
	return sceneOnly ? leaf == scene : inputs.FindKey( leaf ) != NULL;
}

// Only consume the receipt from the verified map bank. Missing receipts or
// loose overrides retain the conservative whole-bank cache key.
static idStr CompileIdentity( const idStr &root, const idDict &inputs, const idStr &scene, const idStr &stem ) {
	const idStr receipt	 = stem + ".rules.sha256";
	const idStr fallback = inputs.GetString( scene );
	if ( !InstalledInput( root, inputs, scene, receipt, true ) ) {
		return fallback;
	}
	idFileLocal file( fileSystem->OpenFileRead( receipt, false ) );
	char		header[ 74 ];
	const int	length = static_cast<int>( sizeof( header ) ) - 1;
	if ( !static_cast<idFile *>( file ) || file->Read( header, length ) != length || header[ length - 1 ] != '\n' ) {
		return fallback;
	}
	header[ length ] = '\0';
	idLexer parser( header, length, receipt,
					LEXFL_ONLYSTRINGS | LEXFL_NOERRORS | LEXFL_NOWARNINGS | LEXFL_NOSTRINGCONCAT );
	idToken hash;
	if ( !parser.CheckTokenString( "compile" ) || !parser.ReadTokenOnLine( &hash ) || hash.Length( ) != 64 ||
		 strspn( hash, "0123456789abcdef" ) != 64 ) {
		return fallback;
	}
	return idStr( "scene " ) + hash;
}

static bool InstalledRecipe( const q3converter::mapEntry_t &map, Recipe &r ) {
	// Surveyed maps use the native scene handler. Their recipe and lighting
	// are already covered by the map bank's compatibility and compile hashes.
	Recipe		  native;
	const Recipe *dependencies = NULL;
	if ( !idStr::Cmp( map.status, "experimental" ) ) {
		native.name = map.id;
		native.key	= map.options;
		native.requirements.Append( "maps/" + native.name + ".map" );
		native.requirements.Append( "maps/" + native.name + ".entities.json" );
		dependencies = &native;
	} else {
		dependencies = SceneDependencies( map );
	}
	if ( !dependencies ) {
		return false;
	}
	r.name			  = map.id;
	const idStr stem  = "maps/" + r.name;
	const idStr title = r.name.Left( 3 );
	// Parent and derived scenes consume the same title package. Keep the
	// actual map name, mounted bytes and recipe in each compile identity.
	const idStr scene = "maps_" + title + ".pk4";
	idStr		root  = cvarSystem->GetCVarString( "fs_cachepath" );
	// Both the game and its isolated compiler mount the same content root.
	// Reuse setup's verified file identity and SHA record across map loads.
	idStr receipts = root;
	receipts.BackSlashesToSlashes( );
	receipts.StripTrailing( '/' );
	idStr leaf;
	receipts.ExtractFileName( leaf );
	const bool managedContent = leaf == "content" && openq4::folder_policy::IsSafeAbsoluteOSPath( receipts );
	receipts.StripFilename( ).AppendPath( "installer" );
	root.AppendPath( "jkx/" );
	root.BackSlashesToSlashes( );
	root.StripTrailing( '/' );
	root += "/";
	size_t length = 0;
	char  *bytes  = static_cast<char *>( SDL_LoadFile( root + "installation.sha256", &length ) );
	if ( !bytes || !length || length > 65536 || memchr( bytes, 0, length ) ) {
		SDL_free( bytes );
		common->Warning( "JKX missing or invalid package checksums for %s", map.id );
		return false;
	}
	idStr text = bytes;
	SDL_free( bytes );
	idLexer lexer( LEXFL_ONLYSTRINGS | LEXFL_ALLOWPATHNAMES | LEXFL_NOFATALERRORS | LEXFL_NOSTRINGESCAPECHARS );
	lexer.LoadMemory( text, text.Length( ), "installation.sha256" );
	idToken		hash;
	idToken		key;
	idDict		inputs;
	idStr		identity = "jkx.compile.3\n" + r.name + "\n" + dependencies->key + "\n";
	const idStr assets	 = "assets_" + title;
	while ( lexer.ReadToken( &hash ) ) {
		if ( hash.Length( ) != 64 || strspn( hash, "0123456789abcdef" ) != 64 || !lexer.ReadTokenOnLine( &key ) ||
			 !Safe( key ) || key.Find( '/' ) >= 0 || !key.CheckExtension( ".pk4" ) ) {
			return false;
		}
		if ( key != scene && key.Cmpn( assets, assets.Length( ) ) && key.Cmpn( "assets_jkx", 10 ) ) {
			continue;
		}
		bool hit = false;
		if ( inputs.FindKey( key ) || !Regular( root + key ) ||
			 ( key == scene && !( managedContent ? FS_VerifyContentPack( root + key, hash, receipts, hit, false )
												 : Digest( root + key ) == hash ) ) ) {
			common->Warning( "JKX missing, duplicate or stale scene input %s", key.c_str( ) );
			return false;
		}
		inputs.Set( key, hash );
		const idStr input = key == scene ? CompileIdentity( root, inputs, scene, stem ) : idStr( hash );
		identity += input + "  " + key + "\n";
	}
	if ( lexer.HadError( ) || !inputs.FindKey( scene ) || !inputs.FindKey( assets + "3.pk4" ) ||
		 !inputs.FindKey( "assets_jkx3.pk4" ) || !inputs.FindKey( "assets_jkx0.pk4" ) ||
		 !inputs.FindKey( assets + "0.pk4" ) || !inputs.FindKey( assets + "1.pk4" ) ||
		 !inputs.FindKey( assets + "2.pk4" ) ) {
		common->Warning( "JKX incomplete package set for %s", map.id );
		return false;
	}
	const idStrList &required = dependencies->requirements;
	for ( int i = 0; i < required.Num( ); ++i ) {
		const idStr &path = required[ i ];
		if ( !CompiledOutput( path ) && !InstalledInput( root, inputs, scene, path, !path.Cmpn( "maps/", 5 ) ) ) {
			common->Warning( "JKX missing or shadowed installed requirement %s for %s", path.c_str( ), map.id );
			return false;
		}
	}
	// A derived scene uses its own geometry and its parent's generated materials.
	const idStr materials = "materials/" + dependencies->name;
	if ( ( map.derived && !InstalledInput( root, inputs, scene, stem + ".map", true ) ) ||
		 !InstalledInput( root, inputs, scene, materials + ".mtr", true ) ||
		 ( required.FindIndex( "maps/" + dependencies->name + ".foliage" ) >= 0 &&
		   !InstalledInput( root, inputs, scene, "materials/" + title + "/surface_sprites.mtr", true ) ) ) {
		common->Warning( "JKX missing or shadowed scene assets for %s", map.id );
		return false;
	}
	// The catalog requirements describe the initial topology pass. Earlier
	// installs had that map but no real projection images or fixture pass.
	if ( dependencies == &outcastSetup ) {
		if ( !InstalledInput( root, inputs, scene, stem + ".fixtures.json", true ) ||
			 !InstalledInput( root, inputs, scene, materials + "_fixtures.mtr", true ) ||
			 !InstalledInput( root, inputs, scene, materials + "_fitted_surface_lights.mtr", true ) ) {
			common->Warning( "JKX missing fitted lighting for %s. Run setup again.", map.id );
			return false;
		}
	}
	byte digest[ idCrypto::SHA256_DIGEST_BYTES ];
	if ( !GridMapDigest( stem + ".map", digest ) ) {
		common->Warning( "JKX cannot read mounted scene %s", map.id );
		return false;
	}
	idCrypto::SHA256Stream stream;
	stream.Update( identity.c_str( ), identity.Length( ) );
	stream.Update( digest, sizeof( digest ) );
	const int variants = q3converter::submap::CompiledVariants( stem );
	if ( variants && !InstalledInput( root, inputs, scene, stem + ".submaps", true ) ) {
		return false;
	}
	for ( int i = 1; i < q3converter::submap::COUNT; ++i ) {
		if ( variants & ( 1 << i ) ) {
			const idStr sibling = stem + q3converter::submap::Suffix( q3converter::submap::variant_t( i ) );
			if ( !InstalledInput( root, inputs, scene, sibling + ".map", true ) ||
				 !GridMapDigest( sibling + ".map", digest ) ) {
				return false;
			}
			stream.Update( sibling.c_str( ), sibling.Length( ) );
			stream.Update( digest, sizeof( digest ) );
			r.requirements.Append( sibling + ".proc" );
			r.requirements.Append( sibling + ".cm" );
			r.requirements.Append( sibling + ".aas32" );
		}
	}
	stream.Final( digest );
	for ( int i = 0; i < int( sizeof( digest ) ); ++i ) {
		r.key += va( "%02x", digest[ i ] );
	}
	r.requirements.Append( stem + ".proc" );
	r.requirements.Append( stem + ".cm" );
	r.requirements.Append( stem + ".aas32" );
	idStrList row;
	row.Append( "command" );
	row.Append( "dmap" );
	row.Append( "savePath" );
	row.Append( "shadowOpt" );
	row.Append( "1" );
	row.Append( stem );
	r.commands.Append( row );
	return true;
}
