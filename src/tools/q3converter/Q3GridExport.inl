// Copyright (C) 2026 JKX
static void ProcAreaInfo( const idCmdArgs &args ) {
	const char				*crcArg = args.Argv( 3 );
	char					*end;
	const unsigned long long crc = strtoull( crcArg, &end, 10 );
	if ( *crcArg < '0' || *crcArg > '9' || *end != '\0' || crc > UINT32_MAX ) {
		common->Warning( "jkxQ3Convert: expected unsigned native map geometry CRC" );
		return;
	}
	double point[ 3 ];
	for ( int axis = 0; axis < 3; ++axis ) {
		const char *arg = args.Argv( axis + 4 );
		point[ axis ]	= strtod( arg, &end );
		if ( end == arg || *end != '\0' ) {
			common->Warning( "jkxQ3Convert: expected finite point coordinates" );
			return;
		}
	}
	idFileLocal file( fileSystem->OpenExplicitFileRead( args.Argv( 2 ) ) );
	if ( static_cast<idFile *>( file ) == NULL ) {
		common->Warning( "jkxQ3Convert: cannot open native PROC '%s'", args.Argv( 2 ) );
		return;
	}
	procAreaView_t		 view;
	procAreaDiagnostic_t diagnostic;
	idList<procAreaBounds_t> bounds;
	const bool				 includeBounds = args.Argc( ) == 8;
	if ( !ReadProcAreas( *static_cast<idFile *>( file ), uint32_t( crc ), bspSettings_t( ), view, diagnostic,
						 includeBounds ? &bounds : NULL ) ) {
		common->Warning( "jkxQ3Convert: native PROC ownership rejected (error %d, node %d)", int( diagnostic.error ),
						 diagnostic.sourceNode );
		return;
	}
	const int area = view.AreaAt( point );
	if ( area == procAreaView_t::INVALID ) {
		common->Warning( "jkxQ3Convert: expected finite point coordinates" );
		return;
	}
	common->Printf( "jkxQ3Convert: native PROC ownership: %d areas, %d nodes, depth %d, point area %d (-1 = solid)\n",
					view.AreaCount( ), view.NodeCount( ), diagnostic.depth, area );
	for ( int index = 0; index < bounds.Num( ); ++index ) {
		const procAreaBounds_t &box = bounds[ index ];
		if ( !box.hasVertices ) {
			common->Printf( "jkxQ3Convert: native PROC area %d has no vertices\n", index );
			continue;
		}
		common->Printf( "jkxQ3Convert: native PROC area %d raw bounds (%g %g %g) (%g %g %g)\n", index,
						double( box.minimum[ 0 ] ), double( box.minimum[ 1 ] ), double( box.minimum[ 2 ] ),
						double( box.maximum[ 0 ] ), double( box.maximum[ 1 ] ), double( box.maximum[ 2 ] ) );
	}
}

static bool GridPathExists( const idStr &path ) {
	idFileLocal file( fileSystem->OpenFileRead( path.c_str( ), false ) );
	return static_cast<idFile *>( file ) != NULL;
}

static bool SourceAmbientBounds( const idStr &map, uint32_t crc, const procAreaView_t &ownership,
								 idList<procAreaBounds_t> &bounds ) {
	if ( sessLocal.IsMapSpawned( ) || renderSystem == NULL ) {
		common->Warning( "jkxQ3Convert: source grid export requires an isolated client at the menu" );
		return false;
	}
	idRenderWorld *allocated = renderSystem->AllocRenderWorld( );
	if ( allocated == NULL ) {
		return false;
	}
	idRenderWorldLocal &world = *static_cast<idRenderWorldLocal *>( allocated );
	bool				success =
		world.InitFromMap( map.c_str( ) ) && world.mapFileCRC == crc && world.NumAreas( ) == ownership.AreaCount( );
	if ( success ) {
		bounds.SetNum( world.NumAreas( ) );
		for ( int area = 0; area < bounds.Num( ); ++area ) {
			const idBounds &renderBounds = world.portalAreas[ area ].globalBounds;
			if ( renderBounds.IsCleared( ) || !bounds[ area ].AddVertex( renderBounds[ 0 ].ToFloatPtr( ) ) ||
				 !bounds[ area ].AddVertex( renderBounds[ 1 ].ToFloatPtr( ) ) ) {
				common->Warning( "jkxQ3Convert: native render area %d has no usable model bounds", area );
				success = false;
				break;
			}
		}
	}
	renderSystem->FreeRenderWorld( allocated );
	return success;
}

// Preserve retail directed RGB separately from the renderer bake. The actor's
// visibility is the strongest channel after interpolation, not the brightest corner.
static bool BuildSightGrid( const bspView_t &bsp, const bspSettings_t &limits, const char *stem, idFile_Memory &file ) {
	if ( !idGameDirPolicy::IsPortableSegment( stem ) ) {
		return false;
	}
	entityView_t	 entities;
	sourceGridView_t grid;
	uint64_t		 work = limits.maximumReferences;
	if ( !entities.Open( bsp ) || !grid.Open( bsp, entities, limits, work ) ) {
		return false;
	}
	const sourceGridLayout_t &layout	   = grid.Layout( );
	const int				  paletteCount = bsp.RecordCount( LUMP_LIGHT_GRID );
	const unsigned char		 *indices	   = bsp.LumpData( LUMP_LIGHT_ARRAY );
	file.Write( "STG1", 4 );
	for ( int axis = 0; axis < 3; ++axis ) {
		file.WriteInt( layout.dimensions[ axis ] );
		file.WriteFloat( static_cast<float>( layout.origin[ axis ] ) );
		file.WriteFloat( layout.spacing[ axis ] );
	}
	file.WriteInt( paletteCount );
	// Save the first cell using each palette entry. An exact lattice sample
	// includes the converter's validated style weights and wall-cell handling.
	idList<int> first;
	first.SetNum( paletteCount );
	for ( int i = 0; i < paletteCount; ++i ) {
		first[ i ] = -1;
	}
	for ( int i = 0; i < layout.cellCount; ++i ) {
		const int slot = indices[ 2 * i ] | ( indices[ 2 * i + 1 ] << 8 );
		if ( slot >= paletteCount ) {
			return false;
		}
		if ( first[ slot ] < 0 ) {
			first[ slot ] = i;
		}
	}
	for ( int i = 0; i < paletteCount; ++i ) {
		int				   cell = first[ i ];
		sourceGridSample_t sample;
		if ( cell >= 0 ) {
			double point[ 3 ];
			for ( int axis = 0; axis < 3; ++axis ) {
				point[ axis ] =
					layout.origin[ axis ] + double( cell % layout.dimensions[ axis ] ) * layout.spacing[ axis ];
				cell /= layout.dimensions[ axis ];
			}
			if ( !grid.Sample( point, sample ) ) {
				return false;
			}
		}
		for ( int channel = 0; channel < 3; ++channel ) {
			file.WriteFloat( sample.validWeight > 0.0 ? static_cast<float>( sample.direct[ channel ] ) : -1.0f );
		}
	}
	return file.Write( indices, layout.cellCount * 2 ) == layout.cellCount * 2;
}

static bool WriteSightGrid( const bspView_t &bsp, const bspSettings_t &limits, const char *stem ) {
	idFile_Memory file;
	if ( !BuildSightGrid( bsp, limits, stem, file ) ) {
		return false;
	}
	const idStr output = outputNamespace.Map( stem ) + ".sightgrid";
	return PublishGeneratedFile( output, file.GetDataPtr( ), file.Length( ) );
}

static bool PublishSourceAmbientGrid( const idStr &map, const sourceGridView_t &grid, const procAreaView_t &ownership,
									  const idList<sourceGridAreaPlan_t> &plans, const bspSettings_t &limits,
									  uint64_t &work, uint32_t crc, const char *sourceHash ) {
	idList<idStr> outputs;
	outputs.SetNum( plans.Num( ) * 3 + 1 );
	const int metadataIndex	 = outputs.Num( ) - 1;
	outputs[ metadataIndex ] = map + ".lightgrid";
	if ( GridPathExists( map + ".lightgridpack" ) || GridPathExists( map + ".lightgridpack.pending" ) ) {
		common->Warning( "jkxQ3Convert: an existing native grid pack would take precedence" );
		return false;
	}
	for ( int area = 0; area < plans.Num( ); ++area ) {
		const idStr prefix		= va( "env/%s/area%d_lightgrid_", map.c_str( ), area );
		outputs[ area * 3 ]		= prefix + "amb.tga";
		outputs[ area * 3 + 1 ] = prefix + "vis.tga";
		outputs[ area * 3 + 2 ] = prefix + "pos.tga";
	}
	for ( int i = 0; i < outputs.Num( ); ++i ) {
		idStr pending = outputs[ i ] + ".pending";
		idStr dds	  = outputs[ i ];
		dds.SetFileExtension( "dds" );
		if ( GridPathExists( outputs[ i ] ) || GridPathExists( pending ) ||
			 ( i != metadataIndex && ( GridPathExists( dds ) || GridPathExists( idStr( "dds/" ) + dds ) ) ) ) {
			common->Warning( "jkxQ3Convert: existing source grid output or image alias for %s", outputs[ i ].c_str( ) );
			return false;
		}
	}

	const idStr	 metadataPending = outputs[ metadataIndex ] + ".pending";
	idList<bool> staged;
	staged.SetNum( outputs.Num( ) );
	for ( int i = 0; i < staged.Num( ); ++i ) {
		staged[ i ] = false;
	}
	int	 total		= 0;
	int	 valid		= 0;
	int	 validBlack = 0;
	bool success	= false;
	{
		idFileLocal metadata( fileSystem->OpenFileWrite( metadataPending.c_str( ) ) );
		staged[ metadataIndex ] = static_cast<idFile *>( metadata ) != NULL;
		if ( staged[ metadataIndex ] ) {
			success = metadata->WriteFloatString( "LGRID 8\n// source ambient SHA-256 %s, native geometry CRC %u\n",
												  sourceHash, crc ) > 0;
		}
		for ( int area = 0; area < plans.Num( ) && success; ++area ) {
			const int	first			  = area * 3;
			const idStr ambientPending	  = outputs[ first ] + ".pending";
			const idStr visibilityPending = outputs[ first + 1 ] + ".pending";
			const idStr positionPending	  = outputs[ first + 2 ] + ".pending";
			idFileLocal ambient( fileSystem->OpenFileWrite( ambientPending.c_str( ) ) );
			idFileLocal visibility( fileSystem->OpenFileWrite( visibilityPending.c_str( ) ) );
			idFileLocal position( fileSystem->OpenFileWrite( positionPending.c_str( ) ) );
			staged[ first ]		= static_cast<idFile *>( ambient ) != NULL;
			staged[ first + 1 ] = static_cast<idFile *>( visibility ) != NULL;
			staged[ first + 2 ] = static_cast<idFile *>( position ) != NULL;
			sourceGridAreaStats_t stats;
			success = staged[ first ] && staged[ first + 1 ] && staged[ first + 2 ] &&
					  WriteSourceAmbientArea( grid, ownership, area, plans[ area ], limits, work, *metadata, *ambient,
											  *visibility, *position, stats ) &&
					  ambient->Sync( ) && visibility->Sync( ) && position->Sync( );
			total += plans[ area ].probeCount;
			valid += stats.valid;
			validBlack += stats.validBlack;
		}
		success = success && valid > 0 && metadata->Sync( );
	}

	// The isolated writable profile is exclusive to this invocation. Publish the
	// metadata last so an incomplete atlas set cannot become a usable grid.
	int promoted = 0;
	for ( ; success && promoted < outputs.Num( ); ++promoted ) {
		const idStr pending = outputs[ promoted ] + ".pending";
		if ( GridPathExists( outputs[ promoted ] ) ||
			 !fileSystem->PromoteFile( pending.c_str( ), outputs[ promoted ].c_str( ) ) ) {
			success = false;
			break;
		}
		staged[ promoted ] = false;
	}
	if ( !success ) {
		bool cleaned = true;
		for ( int i = 0; i < outputs.Num( ); ++i ) {
			const idStr pending = outputs[ i ] + ".pending";
			if ( staged[ i ] ) {
				cleaned &= fileSystem->RemoveFileChecked( pending.c_str( ) );
			}
			if ( i < promoted ) {
				cleaned &= fileSystem->RemoveFileChecked( outputs[ i ].c_str( ) );
			}
		}
		common->Warning( "jkxQ3Convert: source ambient export failed (probes %d, valid %d, cleanup %s)", total, valid,
						 cleaned ? "complete" : "incomplete" );
		return false;
	}
	common->Printf(
		"jkxQ3Convert: wrote source ambient grid %s (%d areas, %d/%d valid probes, %d black-floor probes)\n",
		outputs[ metadataIndex ].c_str( ), plans.Num( ), valid, total, validBlack );
	return true;
}

static void WriteSourceAmbientGrid( const idCmdArgs &args, const bspView_t &bsp, const unsigned char *bytes, int length,
									const bspSettings_t &limits ) {
	char normalized[ 512 ];
	int	 budget;
	if ( !archiveView_t::Normalize( args.Argv( 3 ), normalized ) || strcmp( normalized, args.Argv( 3 ) ) != 0 ||
		 idStr::Cmpn( normalized, "maps/q3convert/", 15 ) != 0 || strchr( normalized, '.' ) != NULL ||
		 !ModelIndex( args.Argv( 4 ), 65537, budget ) || budget == 0 ) {
		common->Warning(
			"jkxQ3Convert: expected a normalized maps/q3convert/ path without extension and probe budget 1..65536" );
		return;
	}
	const idStr map = normalized;
	if ( GridPathExists( map + ".lightgrid" ) || GridPathExists( map + ".lightgrid.pending" ) ||
		 GridPathExists( map + ".lightgridpack" ) || GridPathExists( map + ".lightgridpack.pending" ) ) {
		common->Warning( "jkxQ3Convert: existing grid metadata or pack for the target map" );
		return;
	}
	idStr alternateProc = map;
	alternateProc.SetFileExtension( MD5R_PROC_FILE_EXT );
	const idStr classicProc = map + ".proc";
	const idStr nativeMap	= map + ".map";
	if ( GridPathExists( alternateProc ) || GridPathExists( alternateProc + Lexer::sCompiledFileSuffix ) ||
		 GridPathExists( classicProc + Lexer::sCompiledFileSuffix ) ||
		 GridPathExists( nativeMap + Lexer::sCompiledFileSuffix ) ) {
		common->Warning( "jkxQ3Convert: alternate compiled inputs can override the verified classic map or PROC" );
		return;
	}
	unsigned char digest[ idCrypto::SHA256_DIGEST_BYTES ];
	idCrypto::SHA256( bytes, size_t( length ), digest );
	char		sourceHash[ sizeof( digest ) * 2 + 1 ];
	const char *digits = "0123456789abcdef";
	for ( int i = 0; i < int( sizeof( digest ) ); ++i ) {
		sourceHash[ i * 2 ]		= digits[ digest[ i ] >> 4 ];
		sourceHash[ i * 2 + 1 ] = digits[ digest[ i ] & 15 ];
	}
	sourceHash[ sizeof( digest ) * 2 ] = '\0';
	{
		const idStr sidecar = map + ".entities.json";
		idFileLocal input( fileSystem->OpenFileRead( sidecar.c_str( ), false ) );
		char		header[ 256 ];
		const int	read = static_cast<idFile *>( input ) != NULL ? input->Read( header, sizeof( header ) - 1 ) : 0;
		if ( read > 0 ) {
			header[ read ] = '\0';
		}
		const idStr expected = va( "\"sourceBspSha256\":\"%s\"", sourceHash );
		if ( read <= 0 || strstr( header, expected.c_str( ) ) == NULL ) {
			common->Warning( "jkxQ3Convert: source BSP does not match target converter provenance" );
			return;
		}
	}
	uint32_t crc;
	{
		idMapFile native;
		const int mapBytes = fileSystem->ReadFile( map + ".map", NULL );
		if ( mapBytes <= 0 || mapBytes > 128 * 1024 * 1024 || !native.Parse( map.c_str( ), true, false, false ) ) {
			common->Warning( "jkxQ3Convert: cannot parse the target native map %s", map.c_str( ) );
			return;
		}
		crc = native.GetGeometryCRC( );
	}
	procAreaView_t			 ownership;
	procAreaDiagnostic_t	 diagnostic;
	idList<procAreaBounds_t> compiledBounds;
	{
		const idStr	  proc = map + ".proc";
		idFileLocal	  file( fileSystem->OpenFileRead( proc.c_str( ), false ) );
		bspSettings_t procLimits = limits;
		procLimits.memoryLimit -= length;
		if ( static_cast<idFile *>( file ) == NULL ||
			 !ReadProcAreas( *file, crc, procLimits, ownership, diagnostic, &compiledBounds ) ) {
			common->Warning( "jkxQ3Convert: cannot verify target native PROC (error %d)", int( diagnostic.error ) );
			return;
		}
	}
	for ( int area = 0; area < compiledBounds.Num( ); ++area ) {
		if ( !compiledBounds[ area ].hasVertices ) {
			common->Warning( "jkxQ3Convert: native area %d has no compiled vertices", area );
			return;
		}
	}
	compiledBounds.Clear( );
	idList<procAreaBounds_t> bounds;
	if ( !SourceAmbientBounds( map, crc, ownership, bounds ) ) {
		common->Warning( "jkxQ3Convert: cannot match the target renderer world to the verified PROC" );
		return;
	}

	entityView_t	 entities;
	sourceGridView_t grid;
	uint64_t		 work = limits.maximumReferences;
	if ( !entities.Open( bsp ) || !grid.Open( bsp, entities, limits, work ) ) {
		common->Warning( "jkxQ3Convert: cannot decode source ambient grid (error %d)", int( grid.Error( ) ) );
		return;
	}
	bspSettings_t  writerLimits = limits;
	const uint64_t occupied		= uint64_t( length ) + entities.MemoryBytes( ) + ownership.StorageBytes( ) +
								  uint64_t( bounds.NumAllocated( ) ) * sizeof( procAreaBounds_t );
	if ( occupied >= writerLimits.memoryLimit ) {
		common->Warning( "jkxQ3Convert: source grid export exceeded its working memory budget" );
		return;
	}
	writerLimits.memoryLimit -= size_t( occupied );
	idList<sourceGridAreaPlan_t> plans;
	if ( !PlanSourceAmbientGrid( bounds, grid.Layout( ), budget, writerLimits, plans ) ) {
		common->Warning( "jkxQ3Convert: cannot plan source ambient grid within the requested probe budget" );
		return;
	}
	PublishSourceAmbientGrid( map, grid, ownership, plans, writerLimits, work, crc, sourceHash );
}
