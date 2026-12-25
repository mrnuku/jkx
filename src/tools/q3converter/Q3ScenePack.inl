// Keep scene-dependent declarations, attachments and geometry together.
// A derived map inherits its parent's outputs and owns only its map text.
static bool SceneCommand( sceneStore_t &store, const mapEntry_t &map, const char *base, const char *operation ) {
	const char *stem = map.id + 4;
	idCmdArgs	args;
	args.AppendArg( "jkxQ3Convert" );
	args.AppendArg( operation );
	args.AppendArg( idStr( "@" ) + map.id );
	const bool scene = !idStr::Cmp( operation, "scene" );
	if ( scene ) {
		args.AppendArg( "0" );
	}
	args.AppendArg( stem );
	args.AppendArg( base );
	if ( idStr::Cmp( args.Argv( args.Argc( ) - 1 ), base ) ) {
		return false;
	}
	if ( scene ) {
		if ( !idStr::Cmp( map.lighting, "grouped" ) ) {
			args.AppendArg( "trim-lights" );
			args.AppendArg( "8" );
			args.AppendArg( "64" );
			args.AppendArg( "surface-lights" );
			args.AppendArg( "group-points" );
		}
		const bool post = !idStr::Cmp( map.options, "standalone_post" );
		if ( post ) {
			args.AppendArg( "jk2-runners" );
		}
		args.AppendArg( "brush-world" );
		if ( post ) {
			args.AppendArg( "jk2-player-kyle" );
			args.AppendArg( "skip-provisional-ramps" );
		}
	}
	ConvertBspCommand( args );
	return store.Good( );
}

static bool GenerateScene( sceneStore_t &store, const mapEntry_t &map, const char *base, idStrList &paths,
						   bool recipe ) {
	const bool pit	 = !idStr::Cmp( map.options, "pit" );
	const bool sight = !idStr::Cmp( map.options, "yavin1b" );
	{
		idFileOverlayScope capture( store );
		if ( recipe ) {
#ifdef JKX_SETUP
			assetSet_t			 assets;
			conversionContext_t &context = ConversionContext( );
			if ( context.recipe || !OpenSources( base, assets ) ) {
				return false;
			}
			context.recipeAcademy = context.output.academy;
			context.recipe		  = &context;
			const bool exported	  = jkxSetup::ExportRecipe( map.id, base, store );
			context.recipe		  = NULL;
			if ( !exported ) {
				return false;
			}
#else
			return false;
#endif
		} else if ( ( sight && !SceneCommand( store, map, base, "sight-grid" ) ) ||
					!SceneCommand( store, map, base, "scene" ) ||
					( pit && !SceneCommand( store, map, base, "waypoints" ) ) ) {
			return false;
		}
	}
	if ( !store.Paths( paths ) ) {
		return false;
	}
	const idStr stem = idStr( "maps/" ) + map.id;
	if ( paths.FindIndex( stem + ".map" ) < 0 || paths.FindIndex( stem + ".entities.json" ) < 0 ||
		 ( pit && paths.FindIndex( stem + ".waypoints" ) < 0 ) || ( !pit && paths.FindIndex( stem + ".script" ) < 0 ) ||
		 ( sight && paths.FindIndex( stem + ".sightgrid" ) < 0 ) ) {
		common->Warning( "jkxQ3Convert: missing required outputs for %s", map.id );
		return false;
	}
	return true;
}

static bool StageOutputs( publication_t &transaction, productIndex_t &index, sceneStore_t &store,
						  const idStrList &paths, const idStr &leaf, const char *owner, const idStr &settings,
						  int version ) {
	if ( !version || !paths.Num( ) ||
		 ( !index.keys.FindKey( leaf ) &&
		   openq4::DurableStatusExact( ProductOSPath( leaf ) ) != openq4::DurableReadResult::Missing ) ||
		 !transaction.Reserve( leaf ) ) {
		common->Warning( "jkxQ3Convert: cannot reserve scene pack %s", leaf.c_str( ) );
		return false;
	}
	productSink_t sink;
	if ( !sink.Begin( leaf ) ) {
		return false;
	}
	idCrypto::SHA256Stream stream;
	FingerprintText( stream, "jkx.scene.zip.v1" );
	FingerprintText( stream, owner );
	FingerprintText( stream, settings );
	FingerprintText( stream, va( "%d", version ) );
	idList<productMember_t> members;
	members.SetNum( paths.Num( ) );
	const unsigned started = Sys_Milliseconds( );
	uint64_t	   total   = 0;
	for ( int i = 0; i < paths.Num( ); ++i ) {
		const idStr &path = paths[ i ];
		idList<byte> bytes;
		if ( !path.Cmpn( "jobs/", 5 ) || !path.Cmpn( "q3campaign/", 11 ) || idStr::CheckExtension( path, ".pending" ) ||
			 !store.Fetch( path, bytes ) ) {
			common->Warning( "jkxQ3Convert: unfinished scene member %s", path.c_str( ) );
			return false;
		}
		productMember_t &member = members[ i ];
		member.path				= path;
		member.compress			= !idStr::CheckExtension( path, ".jpg" ) && !idStr::CheckExtension( path, ".png" ) &&
								  !idStr::CheckExtension( path, ".roq" ) && !idStr::CheckExtension( path, ".wav" );
		const char	 *data		= bytes.Num( ) ? reinterpret_cast<const char *>( bytes.Ptr( ) ) : "";
		idFile_Memory content( path, data, bytes.Num( ) );
		if ( !sink.Write( member, content ) ) {
			common->Warning( "jkxQ3Convert: cannot pack %s", path.c_str( ) );
			return false;
		}
		FingerprintText( stream, path );
		FingerprintText( stream, member.digest );
		total += member.size;
		if ( ( i + 1 ) % 256 == 0 || i + 1 == paths.Num( ) ) {
			common->Printf( "jkxQ3Convert: %s %d/%d, %llu bytes, %u ms\n", leaf.c_str( ), i + 1, paths.Num( ),
							static_cast<unsigned long long>( total ), unsigned( Sys_Milliseconds( ) ) - started );
		}
	}
	idStr hash;
	if ( !sink.Finish( ) || !VerifyProducts( leaf, members, 0, members.Num( ), hash ) ||
		 !transaction.Add( leaf, hash ) ) {
		common->Warning( "jkxQ3Convert: scene verification failed for %s", leaf.c_str( ) );
		return false;
	}
	index.keys.Set( leaf, FinishFingerprint( stream ) );
	index.hashes.Set( leaf, hash );
	index.consumers.SetInt( leaf, productIndex_t::Allowed( leaf ) );
	return true;
}

static bool StageScene( publication_t &transaction, productIndex_t &index, sceneStore_t &store, const mapEntry_t &map,
						const idStrList &paths ) {
	idStr name = map.id;
	name.Replace( "/", "_" );
	return StageOutputs( transaction, index, store, paths, "maps_" + name + ".pk4", map.id, SceneSettings( map ),
						 HandlerVersion( map.options ) );
}

// A variant consumes the exact parent map that will be published, including
// its converted material names. Only the derived map belongs in its pack.
static bool StageDerivedScene( publication_t &transaction, productIndex_t &index, sceneStore_t &store,
							   const mapEntry_t &derived ) {
	idList<byte> source;
	idStr		 variant;
	if ( idStr::Cmp( derived.options, "standalone_pit2" ) ||
		 !store.Fetch( idStr( "maps/" ) + derived.source + ".map", source ) ||
		 !BuildPitVariant( reinterpret_cast<const char *>( source.Ptr( ) ), source.Num( ), variant ) ) {
		common->Warning( "jkxQ3Convert: failed to derive %s from %s", derived.id, derived.source );
		return false;
	}
	idStrList outputs;
	outputs.Append( idStr( "maps/" ) + derived.id + ".map" );
	return store.Store( outputs[ 0 ], reinterpret_cast<const byte *>( variant.c_str( ) ), variant.Length( ),
						derived.id ) &&
		   StageScene( transaction, index, store, derived, outputs );
}

#ifdef JKX_SETUP
static bool PublishCampaign( publication_t &transaction, const char *title, const char *base ) {
	productIndex_t		 index;
	sceneStore_t		 store;
	assetSet_t			 assets;
	conversionContext_t &context = ConversionContext( );
	const idStr			 scratch =
		ProductOSPath( va( "jkx-scene-%llu.spool", static_cast<unsigned long long>( Sys_GetClockTicks( ) ) ) );
	idStrList archives;
	if ( context.recipe || !index.Load( ) || !RetailArchives( base, context.output.academy, archives, true ) ||
		 !OpenSources( base, assets ) || !store.Begin( scratch ) ) {
		common->Warning( "jkxQ3Convert: check retail archives, product checksums and scratch access" );
		return false;
	}
	{
		idFileOverlayScope capture( store );
		context.recipeAcademy = context.output.academy;
		context.recipe		  = &context;
		const bool exported	  = jkxSetup::ExportCampaign( title, base, store );
		context.recipe		  = NULL;
		if ( !exported ) {
			return false;
		}
	}
	idStrList paths;
	idStr	  settings;
	for ( int i = 0; i < MapCount( ); ++i ) {
		const mapEntry_t &map = MapEntry( i );
		if ( idStr::Cmpn( map.id, title, 3 ) || !FindMap( map.id, "sp", false ) ) {
			continue;
		}
		if ( map.derived ) {
			if ( !StageDerivedScene( transaction, index, store, map ) ) {
				return false;
			}
		} else if ( !store.Paths( paths, map.id ) || !StageScene( transaction, index, store, map, paths ) ) {
			return false;
		}
		settings += SceneSettings( map ) + "\n";
	}
	const idStr leaf = idStr( "assets_" ) + title + "3.pk4";
	return store.Paths( paths, "" ) && StageOutputs( transaction, index, store, paths, leaf, title, settings, 1 ) &&
		   CommitProducts( transaction, index );
}
#endif

static bool PublishSceneGroup( publication_t &transaction, const mapEntry_t &map, const char *base, bool recipe ) {
	productIndex_t index;
	if ( !index.Load( ) ) {
		common->Warning( "jkxQ3Convert: invalid installation records or modified package" );
		return false;
	}
	sceneStore_t store;
	idStrList	 paths;
	const idStr	 scratch =
		ProductOSPath( va( "jkx-scene-%llu.spool", static_cast<unsigned long long>( Sys_GetClockTicks( ) ) ) );
	if ( !store.Begin( scratch ) || !GenerateScene( store, map, base, paths, recipe ) ||
		 !StageScene( transaction, index, store, map, paths ) ) {
		return false;
	}
	for ( int i = 0; i < MapCount( ); ++i ) {
		const mapEntry_t &derived = MapEntry( i );
		if ( !derived.derived || idStr::Cmp( derived.source, map.id ) || !FindMap( derived.id, "sp", false ) ) {
			continue;
		}
		if ( !StageDerivedScene( transaction, index, store, derived ) ) {
			return false;
		}
	}
	return CommitProducts( transaction, index );
}

static bool ExportScenePack( const char *title, const char *id, const char *base, bool recipe ) {
	const mapEntry_t *map = id ? FindMap( id, "sp", false ) : NULL;
	if ( !cvarSystem->GetCVarBool( "jkx_worker" ) ||
		 ( id && ( !map || map->derived || idStr::Cmpn( map->id, title, 3 ) ) ) || !ValidateMapList( ) ) {
		common->Warning( "jkxQ3Convert: expected a playable source map for %s in an isolated worker", title );
		return false;
	}
	idStr dir = ProductOSPath( "jkx-publish.lock" );
	fileSystem->CreateOSPath( dir );
	dir.StripFilename( );
	{
		publication_t transaction;
		if ( !transaction.Begin( dir ) ) {
			common->Warning( "jkxQ3Convert: %s", transaction.Error( ) );
			return false;
		}
#ifdef JKX_SETUP
		if ( !id && PublishCampaign( transaction, title, base ) ) {
			return true;
		}
#endif
		if ( map && PublishSceneGroup( transaction, *map, base, recipe ) ) {
			return true;
		}
		if ( *transaction.Error( ) ) {
			common->Warning( "jkxQ3Convert: %s", transaction.Error( ) );
		}
	}
	if ( !RecoverPublication( dir ) ) {
		common->Warning( "jkxQ3Convert: interrupted scene publication requires attention" );
	}
	return false;
}
