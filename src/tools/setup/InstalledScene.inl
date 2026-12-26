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

// The export catalog names the cast declarations. Their models and authored
// clips must also be available when the game instantiates the actors offline.
static void InstalledCast( const Recipe &recipe, idStrList &paths ) {
	if ( !recipe.name.Cmpn( "jk2/", 4 ) ) {
		paths.Append( "models/jk2/kyle_gameplay.md5mesh" );
		paths.Append( "models/jk2/tavion.md5mesh" );
		paths.Append( "models/jk2/tavion_idle.md5anim" );
		if ( &recipe == &outcastSetup ) {
			paths.Append( "models/jk2/jan.md5mesh" );
			paths.Append( "models/jk2/jan_ranged_attack.md5anim" );
			paths.Append( "models/jk2/gonk.md5mesh" );
		}
		return;
	}
	static const char *const families[] = { "jedi_tf", "jedi_hm", "jedi_hf", "jedi_kdm", "jedi_rm", "jedi_zf" };
	for ( const char *family : families ) {
		paths.Append( va( "models/jk3/%s.md5mesh", family ) );
	}
	for ( int i = 1; i <= 12; ++i ) {
		paths.Append( va( "models/jk3/cin_student_%d.md5mesh", i ) );
	}
	paths.Append( "models/jk3/academy_pistol.md5mesh" );
	paths.Append( "models/jk3/rosh_penin_walk.md5anim" );
	paths.Append( "models/jk3/rosh_penin_run.md5anim" );
	paths.Append( "models/jk3/rosh_penin_pull.md5anim" );
	paths.Append( "models/jk3/yavin1b_cin_46.md5anim" );
	paths.Append( "sound/jk3_rosh.sndshd" );
	paths.Append( "sound/jk3_jaden_male.sndshd" );
	if ( recipe.name == "jk3/yavin1b" ) {
		paths.Append( "models/jk3/y1b_howler.md5mesh" );
	}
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
	const idStr scene = "maps_" + title + ".pk4";
	idStr		root  = cvarSystem->GetCVarString( "fs_cachepath" );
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
	idStrList required = dependencies->requirements;
	InstalledCast( *dependencies, required );
	for ( int i = 0; i < required.Num( ); ++i ) {
		const idStr &path = required[ i ];
		if ( !CompiledOutput( path ) && !InstalledInput( root, inputs, scene, path, !path.Cmpn( "maps/", 5 ) ) ) {
			common->Warning( "JKX missing or shadowed installed requirement %s for %s", path.c_str( ), map.id );
			return false;
		}
	}
	// Pit2 uses its own geometry but shares Pit's generated materials.
	const idStr materials = "materials/" + dependencies->name;
	if ( ( map.derived && !InstalledInput( root, inputs, scene, stem + ".map", true ) ) ||
		 !InstalledInput( root, inputs, scene, materials + ".mtr", true ) ||
		 ( title == "jk3" && !InstalledInput( root, inputs, scene, "materials/jk3/surface_sprites.mtr", true ) ) ) {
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
