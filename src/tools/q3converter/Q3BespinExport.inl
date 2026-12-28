// Copyright (C) 2026 JKX
static bool PublishBespinLightLayout( const char *inputStem, const char *outputStem, const char *hash,
									  const retainedLightSet_t &lights, const bespinLightLayout_t &layout,
									  const bspSettings_t &limits ) {
	if ( !idGameDirPolicy::IsPortableSegment( inputStem ) || !idGameDirPolicy::IsPortableSegment( outputStem ) ||
		 strchr( inputStem, '.' ) != NULL || strchr( outputStem, '.' ) != NULL || strlen( inputStem ) > 100 ||
		 strlen( outputStem ) > 100 || idStr::Icmp( inputStem, outputStem ) == 0 ) {
		return false;
	}
	const idStr inputBase		= idStr( "maps/q3convert/" ) + inputStem;
	const idStr outputBase		= idStr( "maps/q3convert/" ) + outputStem;
	const idStr map				= outputBase + ".map";
	const idStr material		= idStr( "materials/jk2/" ) + outputStem + "_direct_lights.mtr";
	const idStr pendingMap		= map + ".pending";
	const idStr pendingMaterial = material + ".pending";
	if ( !RefreshFileSlotAvailable( map ) || !RefreshFileSlotAvailable( material ) ||
		 !RefreshCompanionSlotsAvailable( outputBase ) || GridPathExists( outputBase + ".proc" ) ||
		 GridPathExists( outputBase + ".cm" ) || GridPathExists( outputBase + ".lightgridpack" ) ||
		 GridPathExists( map + Lexer::sCompiledFileSuffix ) ) {
		return false;
	}
	const idStr header = va( "{\n\"version\":1,\n\"stringEncoding\":\"source-bytes-as-U+0000-U+00FF\",\n"
							 "\"sourceBspSha256\":\"%s\",",
							 hash );
	{
		idFileLocal provenance( fileSystem->OpenFileRead( inputBase + ".entities.json", false ) );
		char		prefix[ 256 ];
		if ( static_cast<idFile *>( provenance ) == NULL ||
			 provenance->Read( prefix, header.Length( ) ) != header.Length( ) ||
			 memcmp( prefix, header.c_str( ), header.Length( ) ) != 0 ) {
			return false;
		}
	}
	idList<char> original;
	{
		idFileLocal input( fileSystem->OpenFileRead( inputBase + ".map", false ) );
		const int	size = static_cast<idFile *>( input ) != NULL ? input->Length( ) : 0;
		if ( size <= 0 || size > 64 * 1024 * 1024 || uint64_t( size ) * 2 + 65536 > limits.memoryLimit ) {
			return false;
		}
		original.SetNum( size );
		if ( input->Read( original.Ptr( ), size ) != size ) {
			return false;
		}
	}
	const idStr		  sourcePrefix = idStr( "lights/jk2/" ) + inputStem;
	const idMaterial *bakeMaterial = declManager->FindMaterial( sourcePrefix + "/bake_point", false );
	if ( bakeMaterial == NULL || bakeMaterial->TestMaterialFlag( MF_DEFAULTED ) ) {
		return false;
	}
	mapSettings_t settings;
	settings.geometry.limits	= limits;
	settings.retainedLights		= &lights;
	settings.bakeOnlyPoints		= true;
	settings.surfaceLightPrefix = sourcePrefix.c_str( );
	mapReport_t report;
	if ( !ValidateBespinBakeMap( original.Ptr( ), original.Num( ), settings, report ) ) {
		return false;
	}
	const idStr directPrefix = idStr( "lights/jk2/" ) + outputStem;
	bool		success;
	{
		idFileLocal candidate( fileSystem->OpenFileWrite( pendingMap ) );
		idFileLocal decl( fileSystem->OpenFileWrite( pendingMaterial ) );
		success = static_cast<idFile *>( candidate ) != NULL && static_cast<idFile *>( decl ) != NULL &&
				  candidate->Write( original.Ptr( ), original.Num( ) ) == original.Num( ) &&
				  WriteBespinDirectLights( *candidate, *decl, layout, directPrefix.c_str( ), settings, report ) &&
				  candidate->Sync( ) && decl->Sync( );
	}
	idList<idStr> owned;
	if ( success && fileSystem->PromoteFile( pendingMaterial, material ) ) {
		owned.Append( material );
		const idMaterial *directMaterial = DeclManager_RegisterFile( material, DECL_MATERIAL )
											   ? declManager->FindMaterial( directPrefix + "/live_direct", false )
											   : NULL;
		if ( directMaterial != NULL && !directMaterial->TestMaterialFlag( MF_DEFAULTED ) &&
			 idStr::Icmp( directMaterial->GetFileName( ), material ) == 0 &&
			 CopyRefreshCompanions( inputBase, outputBase, owned ) && fileSystem->PromoteFile( pendingMap, map ) ) {
			common->Printf( "jkxQ3Convert: wrote Bespin direct layout %s; compile fresh shadow data before use\n",
							map.c_str( ) );
			return true;
		}
	}
	fileSystem->RemoveFileChecked( pendingMap );
	fileSystem->RemoveFileChecked( pendingMaterial );
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	return false;
}

struct bespinRankTrace_t {
	const worldTriangleTrace_t &triangles;
	const bspSettings_t		   &limits;
};

static bool TraceBespinReceiver( void *context, const bespinReceiver_t &receiver, const float emitter[ 3 ],
								 uint64_t &work, bool &visible ) {
	const bespinRankTrace_t &trace = *static_cast<const bespinRankTrace_t *>( context );
	double					 start[ 3 ];
	double					 end[ 3 ];
	for ( int axis = 0; axis < 3; ++axis ) {
		start[ axis ] = double( receiver.position[ axis ] ) + 0.5 * receiver.normal[ axis ];
		end[ axis ]	  = emitter[ axis ];
	}
	worldTriangleHit_t hit;
	if ( !trace.triangles.Trace( start, end, receiver.sourceSurface, trace.limits, work, hit ) ) {
		return false;
	}
	visible = hit.surface < 0;
	return true;
}

static bool CheckBespinRanking( const bspView_t &bsp, const retainedLightSet_t &lights,
								const idList<bespinReceiver_t> &receivers, const bespinLightRecipe_t &recipe,
								geometrySettings_t geometry, uint64_t &work, bespinLightLayout_t &groups,
								bespinLayoutDiagnostic_t &diagnostic ) {
	idList<bool> opaque;
	opaque.SetNum( bsp.RecordCount( LUMP_SHADERS ) );
	for ( int i = 0; i < opaque.Num( ); ++i ) {
		bspShader_t shader;
		if ( !bsp.ReadShader( i, shader ) ) {
			return false;
		}
		opaque[ i ] = ( shader.contents & raven::CONTENTS_OPAQUE ) != 0 &&
					  ( shader.contents & ( raven::CONTENTS_FOG | raven::CONTENTS_TRANSLUCENT ) ) == 0 &&
					  ( shader.surfaceFlags & ( raven::SURF_SKY | raven::SURF_NODRAW ) ) == 0;
	}
	const uint64_t held =
		uint64_t( receivers.NumAllocated( ) ) * sizeof( bespinReceiver_t ) + opaque.NumAllocated( ) * sizeof( bool );
	if ( held + bsp.FileBytes( ) >= geometry.limits.memoryLimit ) {
		return false;
	}
	geometry.limits.memoryLimit -= size_t( held );
	worldTriangleTrace_t triangles;
	if ( !triangles.Build( bsp, opaque.Ptr( ), opaque.Num( ), geometry, work ) ||
		 uint64_t( bsp.FileBytes( ) ) + triangles.MemoryBytes( ) >= geometry.limits.memoryLimit ) {
		return false;
	}
	geometry.limits.memoryLimit -= size_t( bsp.FileBytes( ) + triangles.MemoryBytes( ) );
	{
		idList<bool> visibility;
		if ( recipe.groupDistance > 0 && !BuildBespinPairVisibility( bsp, lights, recipe.groupDistance, triangles,
																	 geometry.limits, work, visibility ) ) {
			return false;
		}
		bspSettings_t groupLimits = geometry.limits;
		const size_t  maskBytes	  = size_t( visibility.NumAllocated( ) ) * sizeof( bool );
		if ( maskBytes >= groupLimits.memoryLimit ) {
			return false;
		}
		groupLimits.memoryLimit -= maskBytes;
		if ( !BuildBespinLightGroups( lights, recipe.groupDistance, visibility.Ptr( ), visibility.Num( ), groupLimits,
									  work, groups, diagnostic ) ) {
			return false;
		}
	}
	common->Printf(
		"jkxQ3Convert: grouped %d Bespin source lights into %d candidates (opaque brush and triangle visibility)\n",
		groups.sources.Num( ), groups.lights.Num( ) );
	const uint64_t groupBytes = uint64_t( groups.lights.NumAllocated( ) ) * sizeof( bespinLayoutLight_t ) +
								uint64_t( groups.sources.NumAllocated( ) ) * sizeof( int );
	if ( groupBytes >= geometry.limits.memoryLimit ) {
		return false;
	}
	geometry.limits.memoryLimit -= size_t( groupBytes );
	bespinRankTrace_t	trace = { triangles, geometry.limits };
	bespinLightScores_t scores;
	if ( !RankBespinDirectLights( lights, receivers, recipe, TraceBespinReceiver, &trace, geometry.limits, work, groups,
								  scores, diagnostic ) ) {
		return false;
	}
	const uint64_t scoreBytes =
		uint64_t( scores.reference.NumAllocated( ) + scores.contributions.NumAllocated( ) ) * sizeof( float );
	if ( scoreBytes >= geometry.limits.memoryLimit ) {
		return false;
	}
	geometry.limits.memoryLimit -= size_t( scoreBytes );
	bespinShapingReport_t shaped;
	if ( !ShapeBespinDirectLights( receivers, scores, recipe.coverage, geometry.limits, work, groups, shaped,
								   diagnostic ) ) {
		return false;
	}
	common->Printf( "jkxQ3Convert: shaped %d Bespin direct lights (original %.6f, selected %.6f, predicted %.6f)\n",
					shaped.shaped, shaped.originalContribution, shaped.selectedContribution,
					shaped.predictedContribution );
	int direct	   = 0;
	int keys	   = 0;
	int shadowless = 0;
	for ( int i = 0; i < groups.lights.Num( ); ++i ) {
		const bespinLayoutLight_t &light = groups.lights[ i ];
		if ( light.direct ) {
			++direct;
			keys += light.key ? 1 : 0;
			shadowless += light.shadows ? 0 : 1;
		}
	}
	common->Printf( "jkxQ3Convert: ranked Bespin layout (%d direct, %d keys, %d shadowless, %d opaque triangles)\n",
					direct, keys, shadowless, triangles.TriangleCount( ) );
	return true;
}

static void CheckBespinLightLayout( const char *profilePath, const bspView_t &bsp, const idList<unsigned char> &source,
									bspSettings_t limits, const char *inputStem, const char *outputStem,
									bool recipeOnly, int receiverCount ) {
	const char retailHash[] = "8215efa398336f6413ef9708a46cacac974bff15a65a031fee9ebb87290f7060";
	char	   hash[ 65 ];
	HashSourceBytes( source, hash );
	if ( strcmp( hash, retailHash ) != 0 ) {
		common->Warning( "jkxQ3Convert: light-layout-check requires the retail JK2 ffa_bespin BSP" );
		return;
	}
	entityView_t	   entities;
	retainedLightSet_t lights;
	if ( !entities.Open( bsp ) || !lights.Open( entities, source.Num( ) ) || lights.Count( ) != 370 ) {
		common->Warning( "jkxQ3Convert: light-layout-check expected 370 retained retail lights" );
		return;
	}
	idFileLocal	   file( fileSystem->OpenExplicitFileRead( profilePath ) );
	const int	   length	 = static_cast<idFile *>( file ) != NULL ? file->Length( ) : 0;
	const uint64_t heldBytes = uint64_t( source.Num( ) ) + uint64_t( length > 0 ? length : 0 );
	if ( length <= 0 || length > 2 * 1024 * 1024 || heldBytes >= limits.memoryLimit ) {
		common->Warning( "jkxQ3Convert: light-layout-check profile is missing or exceeds its memory budget" );
		return;
	}
	idList<char> profile;
	profile.SetNum( length );
	if ( file->Read( profile.Ptr( ), length ) != length ) {
		common->Warning( "jkxQ3Convert: light-layout-check could not read the profile" );
		return;
	}
	limits.memoryLimit -= size_t( heldBytes );
	bespinLayoutDiagnostic_t diagnostic;
	if ( recipeOnly ) {
		bespinLightRecipe_t recipe;
		if ( !ReadBespinLightRecipe( profile.Ptr( ), length, hash, lights, limits, recipe, diagnostic ) ) {
			common->Warning( "jkxQ3Convert: light-layout-recipe-check rejected recipe (error %d, line %d)",
							 int( diagnostic.error ), diagnostic.line );
			return;
		}
		common->Printf( "jkxQ3Convert: validated Bespin recipe (group %g, budget %d, coverage %.3f, shadowless %.3f)\n",
						double( recipe.groupDistance ), recipe.maxDirect, double( recipe.coverage ),
						double( recipe.shadowless ) );
		if ( receiverCount > 0 ) {
			geometrySettings_t geometry;
			geometry.limits = limits;
			// The sampler accounts for the BSP itself, while the recipe text remains live.
			geometry.limits.memoryLimit += source.Num( );
			uint64_t				 work = geometry.limits.maximumReferences;
			idList<bespinReceiver_t> receivers;
			geometryDiagnostic_t	 sampled;
			if ( !SampleBespinReceivers( bsp, NULL, 0, receiverCount, geometry, work, receivers, sampled ) ) {
				common->Warning( "jkxQ3Convert: Bespin receiver sampling failed (error %d, surface %d)",
								 int( sampled.error ), sampled.sourceIndex );
				return;
			}
			common->Printf( "jkxQ3Convert: sampled %d Bespin receivers (%llu references)\n", receivers.Num( ),
							static_cast<unsigned long long>( sampled.referencesProcessed ) );
			bespinLightLayout_t groups;
			if ( !CheckBespinRanking( bsp, lights, receivers, recipe, geometry, work, groups, diagnostic ) ) {
				common->Warning( "jkxQ3Convert: Bespin layout analysis failed or exhausted its budget (error %d)",
								 int( diagnostic.error ) );
				return;
			}
			if ( inputStem != NULL &&
				 !PublishBespinLightLayout( inputStem, outputStem, hash, lights, groups, limits ) ) {
				common->Warning(
					"jkxQ3Convert: recipe refresh requires a matching bake-only baseline and unused output stem" );
			}
		}
		return;
	}
	bespinLightLayout_t layout;
	if ( !ReadBespinLightLayout( profile.Ptr( ), length, hash, lights, limits, layout, diagnostic ) ) {
		common->Warning( "jkxQ3Convert: light-layout-check rejected profile (error %d, line %d)",
						 int( diagnostic.error ), diagnostic.line );
		return;
	}
	int direct = 0;
	for ( int i = 0; i < layout.lights.Num( ); ++i ) {
		direct += layout.lights[ i ].direct ? 1 : 0;
	}
	common->Printf( "jkxQ3Convert: validated Bespin light layout (%d rows, %d direct lights, %d source IDs)\n",
					layout.lights.Num( ), direct, layout.sources.Num( ) );
	if ( inputStem != NULL && !PublishBespinLightLayout( inputStem, outputStem, hash, lights, layout, limits ) ) {
		common->Warning(
			"jkxQ3Convert: light-layout-refresh requires a matching bake-only baseline and unused output stem" );
	}
}
