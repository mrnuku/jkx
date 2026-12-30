// Copyright (C) 2026 JKX
// Outer sky faces belong to the source shader library. Several unrelated
// shaders and maps may share one box but still need their own cloud layers.
static bool CollectInstalledSkies( assetSet_t &assets, idStrList &boxes ) {
	shaderLibrary_t	  shaders;
	librarySettings_t options;
	options.shaders.limits = ConversionContext( ).limits;
	if ( !shaders.Open( assets, options ) ) {
		common->Warning( "jkxQ3Convert: cannot index retail sky shaders" );
		return false;
	}
	for ( int i = 0; i < shaders.Count( ); ++i ) {
		const libraryDefinition_t &definition = *shaders.Definition( i );
		const shaderView_t		  &source	  = shaders.File( definition.file )->view;
		const int				   index	  = source.FindDirective( definition.shader, -1, "skyparms" );
		if ( index < 0 || shaders.Find( definition.name ) != i ) {
			continue;
		}
		const shaderDirective_t &directive = *source.Directive( index );
		if ( directive.tokenCount < 2 || source.Equal( directive.firstToken + 1, "-" ) ) {
			continue;
		}
		char raw[ 512 ], box[ 512 ];
		if ( !source.CopyToken( directive.firstToken + 1, raw, sizeof( raw ) ) ||
			 !archiveView_t::Normalize( raw, box ) || strlen( box ) > 500 ) {
			common->Warning( "jkxQ3Convert: invalid sky box for %s", definition.name );
			return false;
		}
		boxes.AddUnique( box );
	}
	boxes.Sort( );
	return true;
}

static bool ExportInstalledSkies( assetSet_t &assets, sceneStore_t &store ) {
	conversionContext_t &owner = ConversionContext( );
	idStrList			 boxes;
	if ( !CollectInstalledSkies( assets, boxes ) ) {
		return false;
	}
	int unavailable = 0;
	for ( int i = 0; i < boxes.Num( ); ++i ) {
		if ( owner.limits.cancelled && owner.limits.cancelled( owner.limits.context ) ) {
			return false;
		}
		// Retail archives include unused test shaders without any sky images.
		// Missing boxes stay absent from the catalog so a real use fails at bind time.
		assetReference_t first;
		const idStr		 requested = boxes[ i ] + "_" + SourceSkyFaceName( 0 );
		if ( !assets.Image( requested, first ) || first.builtin ) {
			common->DPrintf( "jkxQ3Convert: unavailable outer sky %s\n", requested.c_str( ) );
			++unavailable;
			continue;
		}
		idStr cube;
		if ( !ExportInstalledSkyCube( assets, boxes[ i ], cube ) ) {
			common->Warning( "jkxQ3Convert: failed to export sky %s", boxes[ i ].c_str( ) );
			return false;
		}
		for ( int face = 0; face < 6; ++face ) {
			const idStr path = cube + "_" + NativeSkyFaceName( face ) + ".tga";
			if ( !store.HasOutput( path ) ) {
				common->Warning( "jkxQ3Convert: missing installed sky face %s", path.c_str( ) );
				return false;
			}
		}
		owner.skySources.Set( boxes[ i ], cube );
	}
	common->Printf( "jkxQ3Convert: %d reusable sky boxes, %d without retail images\n", boxes.Num( ) - unavailable,
					unavailable );
	return true;
}
