// The catalog describes retail export. A compiled scene instead consumes
// mounted products, including the parent scene's assets for a derived map.
static const Recipe *SceneDependencies( const q3converter::mapEntry_t &map ) {
	if ( !LoadCatalog( ) ) {
		return NULL;
	}
	if ( outcastSetup.name == map.id ) {
		return &outcastSetup;
	}
	return Lookup( map.derived ? map.source : map.id );
}

static bool CompiledOutput( const idStr &name ) {
	return idStr::CheckExtension( name, ".proc" ) || idStr::CheckExtension( name, ".cm" ) ||
		   idStr::CheckExtension( name, ".aas32" );
}

static bool InstalledRecipe( const q3converter::mapEntry_t &map, Recipe &r ) {
	const Recipe *dependencies = SceneDependencies( map );
	if ( !dependencies ) {
		return false;
	}
	r.name			  = map.id;
	const idStr stem  = "maps/" + r.name;
	const idStr title = r.name.Left( 3 );
	// Parent and derived scenes consume the same title package. Keep the
	// actual map name, mounted bytes and recipe in each compile identity.
	const idStr scene  = "maps_" + title + ".pk4";
	const idStr legacy = "maps_" + title + "_";
	idStr		root   = cvarSystem->GetCVarString( "fs_cachepath" );
	root.AppendPath( "jkx/" );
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
		if ( !key.Cmpn( legacy, legacy.Length( ) ) ) {
			common->Warning( "JKX obsolete scene input %s. Run setup again.", key.c_str( ) );
			return false;
		}
		if ( key != scene && key.Cmpn( assets, assets.Length( ) ) && key.Cmpn( "assets_jkx", 10 ) ) {
			continue;
		}
		if ( inputs.FindKey( key ) || !Regular( root + key ) || ( key == scene && Digest( root + key ) != hash ) ) {
			common->Warning( "JKX missing, duplicate or stale scene input %s", key.c_str( ) );
			return false;
		}
		inputs.Set( key, hash );
		identity += hash + "  " + key + "\n";
	}
	if ( lexer.HadError( ) || !inputs.FindKey( scene ) || !inputs.FindKey( assets + "3.pk4" ) ||
		 !inputs.FindKey( "assets_jkx3.pk4" ) || !inputs.FindKey( "assets_jkx0.pk4" ) ||
		 !inputs.FindKey( assets + "0.pk4" ) || !inputs.FindKey( assets + "1.pk4" ) ||
		 !inputs.FindKey( assets + "2.pk4" ) ) {
		common->Warning( "JKX incomplete package set for %s", map.id );
		return false;
	}
	for ( int i = 0; i < dependencies->requirements.Num( ); ++i ) {
		const idStr &path = dependencies->requirements[ i ];
		if ( !CompiledOutput( path ) && fileSystem->ReadFile( path, NULL ) <= 0 ) {
			common->Warning( "JKX missing installed requirement %s for %s", path.c_str( ), map.id );
			return false;
		}
	}
	// The catalog requirements describe the initial topology pass. Earlier
	// installs had that map but no real projection images or fixture pass.
	if ( dependencies == &outcastSetup ) {
		const idStr materials = "materials/" + r.name;
		if ( fileSystem->ReadFile( stem + ".fixtures.json", NULL ) <= 0 ||
			 fileSystem->ReadFile( materials + "_fixtures.mtr", NULL ) <= 0 ||
			 fileSystem->ReadFile( materials + "_fitted_surface_lights.mtr", NULL ) <= 0 ) {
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
