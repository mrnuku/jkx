// Copyright (C) 2026 JKX
// Projector fitting needs the area portals from the exact version of the
// map being traced. These two temporary PROCs stay in the export overlay.
// Only the final scene will get collision and AAS on the player's machine.
static bool BuildFitPortals( sceneStore_t &store, const idStr &input ) {
	if ( store.HasOutput( input + ".proc" ) ) {
		return false;
	}
	idCmdArgs command;
	command.TokenizeString( "dmap savePath noAAS noCM shadowOpt 1", false );
	command.AppendArg( input );
	cmdSystem->BufferCommandArgs( CMD_EXEC_NOW, command );
	return store.Good( ) && store.HasOutput( input + ".proc" ) && !store.HasOutput( input + ".lin" );
}

static bool MoveFitOutput( sceneStore_t &store, const idStr &from, const idStr &to ) {
	bool result = false;
	return store.HasOutput( from ) && store.Promote( from, to, result ) && result;
}

static bool AcceptFittedMap( sceneStore_t &store, const idStr &input, const idStr &output ) {
	if ( !store.HasOutput( output + ".map" ) ) {
		common->Warning( "jkxQ3Convert: lighting pass did not produce %s.map", output.c_str( ) );
		return false;
	}
	const char *companions[] = { ".script", ".entities.json" };
	bool		removed		 = false;
	for ( const char *suffix : companions ) {
		idList<byte> before;
		idList<byte> after;
		if ( !store.Fetch( input + suffix, before ) || !store.Fetch( output + suffix, after ) ||
			 before.Num( ) != after.Num( ) || !before.Num( ) || memcmp( before.Ptr( ), after.Ptr( ), before.Num( ) ) ||
			 !store.Remove( output + suffix, removed ) || !removed ) {
			common->Warning( "jkxQ3Convert: unexpected companion change during fitting: %s%s", output.c_str( ),
							 suffix );
			return false;
		}
	}
	return MoveFitOutput( store, output + ".map", input + ".map" ) && store.Remove( input + ".proc", removed ) &&
		   removed;
}

// Keep each fitted projector and its depth ramp. Only its XY image can
// borrow the first byte-identical mask in declaration order. Do this in
// the installation overlay so independent refreshes remain self-contained.
static bool InternFitMasks( sceneStore_t &store, const idStr &material, const idStr &prefix ) {
	idList<byte> source;
	if ( !store.Fetch( material, source ) || !source.Num( ) ) {
		return false;
	}
	source.Append( 0 );
	const char *text = reinterpret_cast<const char *>( source.Ptr( ) );
	idLexer		lex( LEXFL_ALLOWPATHNAMES | LEXFL_NOFATALERRORS );
	if ( !lex.LoadMemory( text, source.Num( ) - 1, material ) ) {
		return false;
	}
	idDict		 masks;
	idList<byte> image;
	idList<byte> prior;
	idToken		 token;
	idStr		 result;
	int			 copied = 0;
	while ( lex.ReadToken( &token ) ) {
		if ( token != "map" ) {
			continue;
		}
		if ( !lex.ReadToken( &token ) ) {
			return false;
		}
		if ( token.Cmpn( prefix, prefix.Length( ) ) || token.Right( 7 ) != "_xy.tga" ) {
			continue;
		}
		if ( !store.Fetch( token, image ) || !image.Num( ) ) {
			return false;
		}
		char digest[ 65 ];
		HashSourceBytes( image, digest );
		const char *first = masks.GetString( digest );
		if ( !*first ) {
			masks.Set( digest, token );
			continue;
		}
		if ( token == first ) {
			continue;
		}
		const int end	  = lex.GetFileOffset( );
		const int begin	  = end - token.Length( );
		bool	  removed = false;
		if ( begin < copied || memcmp( text + begin, token.c_str( ), token.Length( ) ) ||
			 !store.Fetch( first, prior ) || prior.Num( ) != image.Num( ) ||
			 memcmp( prior.Ptr( ), image.Ptr( ), image.Num( ) ) || !store.Remove( token, removed ) || !removed ) {
			return false;
		}
		result.Append( text + copied, begin - copied );
		result += first;
		copied = end;
	}
	if ( lex.HadError( ) ) {
		return false;
	}
	if ( !copied ) {
		return true;
	}
	result.Append( text + copied, source.Num( ) - 1 - copied );
	bool removed = false;
	return store.Remove( material, removed ) && removed &&
		   store.Store( material, reinterpret_cast<const byte *>( result.c_str( ) ), result.Length( ) );
}

static bool FitSceneLighting( sceneStore_t &store, const mapEntry_t &map, assetSet_t &assets, const char *base,
							  bool install ) {
	const outputNamespaceScope_t scene( outputNamespace.assets );
	if ( !outputNamespace.SetRuleSource( map.source ) ) {
		return false;
	}
	const char		*stem	   = map.id + 4;
	const idStr		 input	   = outputNamespace.Map( stem );
	const idStr		 fitted	   = idStr( stem ) + "_fitted";
	const idStr		 fixtures  = idStr( stem ) + "_fixtures";
	const idStr		 materials = outputNamespace.Assets( "materials" );
	const idStr		 lights	   = outputNamespace.Assets( "lights" );
	assetReference_t source;
	idList<byte>	 bytes;
	bspView_t		 bsp;
	idStrList		 paths;
	if ( !assets.Find( map.source, source ) || !assets.Read( source, bytes ) ||
		 !bsp.Open( bytes.Ptr( ), bytes.Num( ), ConversionContext( ).limits ) || !store.SelectScene( map.id, true ) ||
		 !store.Paths( paths, map.id ) ) {
		return false;
	}
	// Declaration folder scans precede setup. Register the scene's generated
	// shaders before dmap decides which brush faces seal the world.
	for ( int i = 0; i < paths.Num( ); ++i ) {
		if ( paths[ i ].CheckExtension( ".mtr" ) && !DeclManager_RegisterFile( paths[ i ], DECL_MATERIAL ) ) {
			common->Warning( "jkxQ3Convert: cannot register %s", paths[ i ].c_str( ) );
			return false;
		}
	}
	if ( !BuildFitPortals( store, input ) ) {
		return false;
	}
	idCmdArgs	surface;
	const char *fitArgs[] = { "jkxQ3Convert",
							  "surface-refresh",
							  map.source,
							  stem,
							  fitted.c_str( ),
							  base,
							  "trim-depth",
							  "8",
							  "64",
							  "trim-area-sides",
							  "trim-world-triangles",
							  "trim-static-models",
							  "refresh-movers" };
	for ( const char *arg : fitArgs ) {
		surface.AppendArg( arg );
	}
	RefreshSurfaceLighting( surface, bsp, bytes, true, true, true, true, true );
	const idStr fittedMaterial = materials + fitted + "_surface_lights.mtr";
	if ( !AcceptFittedMap( store, input, outputNamespace.Map( fitted ) ) ||
		 ( install && !InternFitMasks( store, fittedMaterial, lights + fitted + "/" ) ) ||
		 !DeclManager_RegisterFile( fittedMaterial, DECL_MATERIAL ) || !BuildFitPortals( store, input ) ) {
		return false;
	}
	idCmdArgs	fixture;
	const char *fixtureArgs[] = { "jkxQ3Convert", "fixture-refresh", map.source, stem, fixtures.c_str( ), base };
	for ( const char *arg : fixtureArgs ) {
		fixture.AppendArg( arg );
	}
	const char *previous	  = outputNamespace.lightStem;
	outputNamespace.lightStem = stem;
	RefreshFixtureLighting( fixture, bsp, bytes );
	outputNamespace.lightStem = previous;
	const idStr replacement	  = outputNamespace.Map( fixtures );
	if ( !AcceptFittedMap( store, input, replacement ) ||
		 !MoveFitOutput( store, replacement + ".fixtures.json", input + ".fixtures.json" ) ||
		 !MoveFitOutput( store, materials + fixtures + "_fixtures.mtr", materials + stem + "_fixtures.mtr" ) ||
		 !store.Paths( paths, map.id ) ) {
		return false;
	}
	const idStr prefix = lights + fixtures + "/";
	int			ramps  = 0;
	for ( int i = 0; i < paths.Num( ); ++i ) {
		if ( !paths[ i ].Cmpn( prefix, prefix.Length( ) ) ) {
			if ( !MoveFitOutput( store, paths[ i ],
								 lights + stem + "/" + ( paths[ i ].c_str( ) + prefix.Length( ) ) ) ) {
				return false;
			}
			++ramps;
		}
	}
	return ramps > 0 &&
		   ( !install || InternFitMasks( store, materials + stem + "_fixtures.mtr", lights + stem + "/" ) ) &&
		   store.SelectScene( NULL );
}
