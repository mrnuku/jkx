// Copyright (C) 2026 JKX
static bool PublishSceneMedia( const idStr &path, const void *bytes, int size, uint64_t &output, idList<idStr> &owned );

// A flat end cap has constant normals even when its rim belongs to a
// tessellated patch. Recover only a single connected fan with evidence of
// quadratic subdivision. Unlinked flat brush fragments can also form fans.
static bool CompiledCurveCap( const bspView_t &bsp, const bspSurface_t &surface ) {
	const int count		= surface.vertexCount;
	const int triangles = surface.indexCount / 3;
	if ( count < 6 || count > MAX_BRUSH_UV_VERTICES || ( triangles != count - 2 && triangles != count - 1 ) ||
		 triangles * 3 != surface.indexCount ) {
		return false;
	}
	int indices[ MAX_BRUSH_UV_VERTICES * 3 ];
	int uses[ MAX_BRUSH_UV_VERTICES ] = { };
	for ( int i = 0; i < surface.indexCount; ++i ) {
		int &index = indices[ i ];
		if ( !bsp.ReadIndex( surface.firstIndex + i, index ) || index < 0 || index >= count ) {
			return false;
		}
		++uses[ index ];
	}
	int hub = 0;
	while ( hub < count && uses[ hub ] != triangles ) {
		++hub;
	}
	if ( hub == count ) {
		return false;
	}
	int	 next[ MAX_BRUSH_UV_VERTICES ];
	bool incoming[ MAX_BRUSH_UV_VERTICES ] = { };
	for ( int i = 0; i < count; ++i ) {
		next[ i ] = -1;
	}
	for ( int i = 0; i < surface.indexCount; i += 3 ) {
		const int *tri	  = indices + i;
		const int  corner = tri[ 0 ] == hub ? 0 : tri[ 1 ] == hub ? 1 : 2;
		const int  a	  = tri[ ( corner + 1 ) % 3 ];
		const int  b	  = tri[ ( corner + 2 ) % 3 ];
		if ( tri[ corner ] != hub || a == hub || b == hub || a == b || next[ a ] >= 0 || incoming[ b ] ) {
			return false;
		}
		next[ a ]	  = b;
		incoming[ b ] = true;
	}
	int start = hub == 0 ? 1 : 0;
	for ( int i = 0; i < count; ++i ) {
		if ( i != hub && !incoming[ i ] ) {
			start = i;
		}
	}
	idVec3 rim[ MAX_BRUSH_UV_VERTICES ];
	int	   at = start;
	for ( int i = 0; i < count - 1; ++i ) {
		bspVertex_t v;
		if ( at < 0 || ( i && at == start ) || !bsp.ReadVertex( surface.firstVertex + at, v ) ) {
			return false;
		}
		rim[ i ].Set( v.xyz[ 0 ], v.xyz[ 1 ], v.xyz[ 2 ] );
		at = next[ at ];
	}
	if ( at != ( triangles == count - 1 ? start : -1 ) ) {
		return false;
	}
	// Uniform steps along a quadratic have a constant second difference.
	const float epsilon	 = 0.0001f;
	int			run		 = 0;
	idVec3		previous = vec3_origin;
	for ( int i = 2; i < count - 1; ++i ) {
		const idVec3 step  = rim[ i ] - rim[ i - 1 ];
		const idVec3 delta = step - ( rim[ i - 1 ] - rim[ i - 2 ] );
		run				   = previous.Compare( delta, epsilon ) ? run + 1 : 1;
		if ( run >= 3 && step.Cross( delta ).LengthSqr( ) > epsilon ) {
			return true;
		}
		previous = delta;
	}
	// Four quarter arcs with just one midpoint apiece. The tangent
	// intersection of adjacent radii A and B is A+B relative to the hub.
	if ( at == start && triangles == 8 ) {
		bspVertex_t v;
		if ( !bsp.ReadVertex( surface.firstVertex + hub, v ) ) {
			return false;
		}
		const idVec3 center( v.xyz[ 0 ], v.xyz[ 1 ], v.xyz[ 2 ] );
		for ( int offset = 0; offset < 2; ++offset ) {
			bool matches = true;
			for ( int i = offset; i < 8; i += 2 ) {
				const idVec3 a = rim[ i ] - center;
				const idVec3 b = rim[ ( i + 2 ) % 8 ] - center;
				if ( !a.Compare( center - rim[ ( i + 4 ) % 8 ], epsilon ) ||
					 !( ( a + b ) * 0.75f ).Compare( rim[ ( i + 1 ) % 8 ] - center, epsilon ) ) {
					matches = false;
					break;
				}
			}
			if ( matches ) {
				return true;
			}
		}
	}
	return false;
}

// Raven can store tessellated curves as planar draw batches. Their
// interpolated normals survive, but there is no brush or patch control net.
// Keep their exact indices and vertex attributes in one inlined map model.
static bool SelectCompiledFaces( const bspView_t &bsp, const brushSiblingIndex_t &siblings,
								 const mapSettings_t &settings, const idList<bool> &sprites, idList<bool> &skip,
								 int &selected, lwoFacetSelection_t &facets, uint64_t &work ) {
	bspModel_t world;
	if ( !bsp.ReadModel( 0, world ) || uint64_t( world.surfaceCount ) > work ) {
		return false;
	}
	work -= world.surfaceCount;
	skip.SetNum( bsp.RecordCount( LUMP_SURFACES ) );
	facets.offsets.SetNum( skip.Num( ) );
	for ( int i = 0; i < skip.Num( ); ++i )
		facets.offsets[ i ] = -1;
	for ( int i = world.firstSurface; i < world.firstSurface + world.surfaceCount; ++i ) {
		skip[ i ] = true;
		const brushProjection_t &projection = ( *settings.projectedSurfaces )[ i ];
		if ( projection.brush >= 0 ) {
			bspSurface_t face;
			if ( !bsp.ReadSurface( i, face ) || !siblings.SelectFacets( bsp, i, face, projection, work, facets ) )
				return false;
			if ( facets.offsets[ i ] >= 0 ) {
				skip[ i ] = false;
				++selected;
			}
			continue;
		}
		if ( ( *settings.nativeSurfaces )[ i ] ||
			 ( siblings.HasBrushLink( i ) && !siblings.IsPane( i ) && !siblings.WorldDraw( i ) ) ||
			 siblings.Owners( )[ i ] ) {
			continue;
		}
		bspSurface_t surface;
		if ( !bsp.ReadSurface( i, surface ) ) {
			return false;
		}
		if ( surface.type != MST_PLANAR || surface.indexCount < 3 || surface.vertexCount < 3 ||
			 !settings.brushMaterials[ surface.shader ] || sprites[ surface.shader ] ) {
			continue;
		}
		bspShader_t shader;
		if ( !bsp.ReadShader( surface.shader, shader ) || uint64_t( surface.vertexCount ) > work ) {
			return false;
		}
		work -= surface.vertexCount;
		if ( shader.surfaceFlags & ( raven::SURF_NODRAW | raven::SURF_SKY ) || shader.contents & raven::CONTENTS_FOG ) {
			continue;
		}
		// A brush link describes ownership, not successful UV projection.
		// After all brush and patch passes, keep the original indexed face
		// if none of its world sides could represent the drawing.
		// A compiled mesh can be split into flat per-facet batches by the
		// Raven compiler. Its material path survives even without smooth
		// normals or a direct brush link.
		if ( siblings.WorldDraw( i ) || siblings.IsPane( i ) || !idStr::Icmpn( shader.name, "models/", 7 ) ) {
			skip[ i ] = false;
			++selected;
			continue;
		}
		idVec3 first = vec3_origin;
		for ( int j = 0; j < surface.vertexCount; ++j ) {
			bspVertex_t v;
			if ( !bsp.ReadVertex( surface.firstVertex + j, v ) ) {
				return false;
			}
			const idVec3 normal( v.normal[ 0 ], v.normal[ 1 ], v.normal[ 2 ] );
			if ( j == 0 ) {
				first = normal;
			} else if ( !first.Compare( normal, 0.0001f ) ) {
				skip[ i ] = false;
				++selected;
				break;
			}
		}
		if ( skip[ i ] && surface.vertexCount <= MAX_BRUSH_UV_VERTICES ) {
			const uint64_t cost = uint64_t( surface.vertexCount ) + surface.indexCount;
			if ( cost > work ) {
				return false;
			}
			work -= cost;
			bool supported;
			if ( !siblings.CheckSupport( bsp, surface, work, supported ) )
				return false;
			if ( !supported || CompiledCurveCap( bsp, surface ) ) {
				skip[ i ] = false;
				++selected;
			}
		}
	}
	return true;
}

static bool ExportMap( const bspView_t &bsp, const unsigned char *sourceBytes, int modelIndex, const char *stem,
					   bool withModel, const char *const *materials = NULL, int materialCount = 0,
					   uint64_t extraHeld = 0, uint64_t remainingWork = 64u * 1024u * 1024u,
					   uint64_t remainingOutput = 512u * 1024u * 1024u, const mapFog_t *fogs = NULL, int fogCount = 0,
					   const sunLight_t *suns = NULL, int sunCount = 0, const lightRaySettings_t *pointTrim = NULL,
					   const lightRaySettings_t *spotTrim = NULL, const mapSurfaceLight_t *surfaceLights = NULL,
					   int surfaceLightCount = 0, bool groupPoints = false, campaignRunners_t *campaign = NULL,
					   const procAreaView_t *projectorAreas = NULL, uint32_t projectorMapCRC = 0,
					   bool inlineWorld = false, bool bakeOnlyPoints = false,
					   const worldTriangleTrace_t *worldTriangles = NULL, bool skipProvisionalRamps = false,
					   bool brushWorld = false, const idStr *bakedEntities = NULL, const arena_t *arena = NULL,
					   const bool *terrainBlends = NULL, bool hasSceneSky = false,
					   const idList<int> *bakedSurfaces = NULL, const idList<mapVolumeCue_t> *volumeCues = NULL,
					   const idList<mapPortal_t> *portals = NULL, const idList<mapRemap_t> *remaps = NULL,
					   const idStr *weatherMedia = NULL, idList<idStr> *sceneFiles = NULL,
					   mapRules_t *sceneRules = NULL ) {
	entitySettings_t entitySettings;
	entitySettings.limits.maximumReferences = remainingWork;
	if ( brushWorld ) {
		if ( materials == NULL || materialCount != bsp.RecordCount( LUMP_SHADERS ) ) {
			return false;
		}
		extraHeld +=
			( uint64_t( bsp.RecordCount( LUMP_SURFACES ) ) + 16 ) *
			( 3 * sizeof( bool ) + 8 * sizeof( int ) + sizeof( brushProjection_t ) + 2 * sizeof( unsigned char ) );
		extraHeld += ( uint64_t( bsp.RecordCount( LUMP_INDICES ) ) / 3 + 16 ) * sizeof( bool );
		extraHeld += ( uint64_t( bsp.RecordCount( LUMP_BRUSH_SIDES ) ) + 16 ) * 4 * sizeof( int );
		extraHeld += ( uint64_t( bsp.RecordCount( LUMP_PLANES ) ) + 16 ) * sizeof( int );
		extraHeld +=
			( uint64_t( bsp.RecordCount( LUMP_SHADERS ) ) + 16 ) * ( 2 * sizeof( int ) + sizeof( siblingUV_t ) );
	}
	if ( extraHeld >= entitySettings.limits.memoryLimit ) {
		common->Warning( "jkxQ3Convert: scene dependencies exhaust working memory" );
		return false;
	}
	entitySettings.limits.memoryLimit -= size_t( extraHeld );
	entityView_t entities;
	if ( !entities.Open( bsp, entitySettings ) ) {
		common->Warning( "jkxQ3Convert: source entity decode failed (%d, entity %d, byte %d)",
						 int( entities.Diagnostic( ).error ), entities.Diagnostic( ).entity,
						 entities.Diagnostic( ).offset );
		return false;
	}
	mapSettings_t	   settings;
	idList<mapStart_t> starts;
	settings.geometry.limits.memoryLimit -= size_t( extraHeld );
	settings.geometry.limits.maximumReferences = remainingWork;
	if ( !PrepareStarts( bsp, modelIndex, entities, starts, settings.geometry, campaign != NULL,
						 outputNamespace.academy, arena != NULL ) ) {
		return false;
	}
	const idStr ruleKey = idStr( outputNamespace.academy ? "jk3/" : "jk2/" ) + outputNamespace.RuleStem( stem );
	mapRules_t	localRules;
	mapRules_t &rules = sceneRules ? *sceneRules : localRules;
	if ( modelIndex == 0 && !sceneRules && !ReadSourceRules( ruleKey, rules, sourceBytes, bsp.FileBytes( ) ) ) {
		return false;
	}
	const char		  *shaftMaterial = rules.scene.GetString( "shaftMaterial" );
	retainedLightSet_t lights;
	ambientLight_t	   ambient;
	sunLight_t		   gridSun;
	idList<int>		   sunShafts;
	if ( materials != NULL && modelIndex == 0 ) {
		bspModel_t world;
		if ( !bsp.ReadModel( 0, world ) || !DecodeAmbientLight( entities, world, ambient, outputNamespace.academy ) ) {
			common->Warning( "jkxQ3Convert: invalid worldspawn ambient lighting or world bounds" );
			return false;
		}
		settings.ambient = &ambient;
		if ( hasSceneSky && sunCount == 0 && starts.Num( ) && bsp.RecordCount( LUMP_LIGHT_ARRAY ) > 0 ) {
			sourceGridView_t grid;
			uint64_t		&work = settings.geometry.limits.maximumReferences;
			if ( grid.Open( bsp, entities, settings.geometry.limits, work ) &&
				 ( RecoverGridSun( grid, world, starts[ 0 ].origin, work, gridSun ) ||
				   ( brushWorld && *shaftMaterial &&
					 RecoverShaftSun( bsp, grid, world, shaftMaterial, starts[ 0 ].origin, work, gridSun,
									  sunShafts ) ) ) ) {
				suns	 = &gridSun;
				sunCount = 1;
				common->Printf( "jkxQ3Convert: recovered grid sun direction %g %g %g color %g %g %g\n",
								gridSun.direction[ 0 ], gridSun.direction[ 1 ], gridSun.direction[ 2 ],
								gridSun.color[ 0 ], gridSun.color[ 1 ], gridSun.color[ 2 ] );
			}
		}
		lightSettings_t lightSettings;
		lightSettings.limits				   = entitySettings.limits;
		lightSettings.limits.maximumReferences = settings.geometry.limits.maximumReferences;
		lightSettings.q3map2TargetCompatibility = true;
		const uint64_t sourceHeld =
			uint64_t( bsp.FileBytes( ) ) + uint64_t( starts.NumAllocated( ) ) * sizeof( mapStart_t );
		if ( !lights.Open( entities, sourceHeld, lightSettings ) ) {
			common->Warning( "jkxQ3Convert: retained light export failed (%d, entity %d)",
							 int( lights.Diagnostic( ).error ), lights.Diagnostic( ).sourceEntity );
			return false;
		}
		for ( int index = 0; index < lights.Count( ); ++index ) {
			const retainedLight_t &light = *lights.Light( index );
			if ( light.ambiguousTargetResolved ) {
				common->Warning( "jkxQ3Convert: source light %d has an ambiguous target; selected entity %d by the "
								 "q3map2 first-exact compatibility rule",
								 light.sourceEntity, light.targetEntity );
			}
			if ( light.missingTargetFallback ) {
				const entityString_t &target = *entities.Find( light.sourceEntity, "target" );
				common->Warning(
					"jkxQ3Convert: source light %d target '%.*s' is absent; exported as a point at its authored origin",
					light.sourceEntity, Min( target.length, 96 ), entities.StringData( target ) );
			}
		}
		const uint64_t lightStorage = uint64_t( lights.Count( ) + 16 ) * sizeof( retainedLight_t );
		if ( lightStorage >= settings.geometry.limits.memoryLimit ) {
			common->Warning( "jkxQ3Convert: retained lights exhaust scene working memory" );
			return false;
		}
		settings.geometry.limits.memoryLimit -= size_t( lightStorage );
		settings.geometry.limits.maximumReferences -= lights.Diagnostic( ).references;
		settings.retainedLights = &lights;
		settings.pointTrim		= pointTrim;
		settings.spotTrim		= spotTrim;
		settings.projectorAreas = projectorAreas;
		settings.worldTriangles = worldTriangles;
		settings.inlineWorld	= inlineWorld;
		settings.bakeOnlyPoints = bakeOnlyPoints;
	}
	settings.entities	= &entities;
	settings.surfaceSource = &bsp;
	settings.starts		= starts.Ptr( );
	settings.startCount = starts.Num( );
	settings.fogs		   = fogs;
	settings.fogCount	   = fogCount;
	settings.surfaceLights	   = surfaceLights;
	settings.surfaceLightCount = surfaceLightCount;
	settings.groupPoints	   = groupPoints;
	settings.suns			 = suns;
	settings.sunCount		 = sunCount;
	// Brush worlds already retain the authored solids. Reconstruct BSP cells only for mesh worlds.
	settings.structuralCells = materials != NULL && !brushWorld;
	unsigned char digest[ 32 ];
	idCrypto::SHA256( sourceBytes, size_t( bsp.FileBytes( ) ), digest );
	char		sourceHash[ 65 ];
	const char *hex = "0123456789abcdef";
	for ( int i = 0; i < 32; ++i ) {
		sourceHash[ i * 2 ]		= hex[ digest[ i ] >> 4 ];
		sourceHash[ i * 2 + 1 ] = hex[ digest[ i ] & 15 ];
	}
	sourceHash[ 64 ]		 = '\0';
	settings.sourceBspSha256 = sourceHash;
	if ( arena != NULL ) {
		settings.multiplayerArena = true;
		settings.botLevelFlags = arena->levelFlags;
	}
	settings.assetNamespace	 = outputNamespace.assets;
	settings.academyScene	 = outputNamespace.academy && modelIndex == 0 && materials != NULL;
	const idStr base		 = idStr( outputNamespace.maps ) + "/" + stem;
	idStr		outputs[ 7 ];
	outputs[ 0 ] = outputNamespace.Assets( "materials" ) + stem + ".mtr";
	outputs[ 1 ] = idStr( "maps/" ) + base + ".map";
	outputs[ 2 ] = idStr( "maps/" ) + base + ".entities.json";
	outputs[ 3 ] =
		brushWorld ? idStr( "reports/" ) + base + ".residual.lwo" : outputNamespace.Assets( "models" ) + stem + ".lwo";
	outputs[ 4 ] = idStr( "maps/" ) + base + ".script";
	settings.campaignModelStem = stem;
	idFile_Memory asteroidDefs;
	if ( arena && outputNamespace.academy && sceneFiles ) {
		settings.asteroidDefs = &asteroidDefs;
	}
	settings.volumeCues		   = volumeCues;
	settings.remaps			   = remaps;
	if ( weatherMedia ) {
		for ( int i = 0; i < WEATHER_BINDINGS; ++i ) {
			settings.weatherMedia[ i ] = weatherMedia[ i ].c_str( );
		}
	}
	settings.portals		   = portals;
	if ( campaign != NULL ) {
		settings.objectImpactRoot	 = campaign->objectImpactRoot.c_str( );
		settings.installedGuns		 = campaign->installedGuns;
		settings.objectHurt			 = campaign->objectHurt;
		settings.jk2PlayerDefinition = campaign->playerDefinition;
		settings.jk2Campaign		 = !settings.academyScene && !settings.multiplayerArena;
		settings.arenaRoffs			 = &campaign->arenaRoffs;
		settings.directMotions		 = &campaign->directMotions;
		settings.behaviorPrograms	 = &campaign->behaviorPrograms;
		settings.requiredSpeakers	 = &campaign->requiredSpeakers;
		settings.entitySpawns		 = &campaign->entitySpawns;
		settings.vehicleCallbacks	 = &campaign->vehicleCallbacks;
		settings.scriptRunners		 = campaign->entries.Ptr( );
		settings.railSounds			 = campaign->railSounds;
		settings.scriptRunnerCount = campaign->entries.Num( );
	}
	if ( campaign && settings.jk2Campaign && campaign->script.Length( ) == 0 ) {
		// An untriggered Tavion spawns directly in a standalone duel. Named
		// or scripted opponents must remain under the campaign's control.
		int	 opponents = 0;
		bool tavion	   = false;
		for ( int i = 1; i < entities.Count( ); ++i ) {
			const entityString_t *type = entities.Find( i, "classname" );
			if ( !type || type->length < 4 || idStr::Icmpn( entities.StringData( *type ), "NPC_", 4 ) ) {
				continue;
			}
			++opponents;
			tavion = entities.Equal( *type, "NPC_Tavion" ) && !entities.Find( i, "targetname" ) &&
					 !entities.Find( i, "spawnscript" ) && !entities.Find( i, "script_targetname" );
		}
		settings.jk2TavionDuel = opponents == 1 && tavion;
	}
	outputs[ 5 ] = idStr( "reports/" ) + base + ".surfaces.tsv";
	outputs[ 6 ] = outputNamespace.Assets( "models" ) + stem + "_faces.lwo";
	idStr	   pending[ 7 ];
	const bool hasScript = campaign != NULL && campaign->script.Length( ) > 0;
	const int  count	 = brushWorld ? 7 : ( hasScript ? 5 : ( withModel ? 4 : 3 ) );
	for ( int i = 0; i < count; ++i ) {
		if ( i == 4 && !hasScript ) {
			continue;
		}
		pending[ i ] = i == 1 && projectorAreas != NULL ? idStr( "maps/" ) + base + "_area_pending.map"
														: outputs[ i ] + ".pending";
		if ( fileSystem->ReadFile( outputs[ i ], NULL ) >= 0 || fileSystem->ReadFile( pending[ i ], NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: output set already exists: %s", outputs[ i ].c_str( ) );
			return false;
		}
	}
	const idStr prefix			   = outputNamespace.Assets( "textures" ) + stem + "/collision";
	settings.materialPrefix = prefix.c_str( );
	const idStr surfaceLightPrefix = outputNamespace.Assets( "lights" ) + outputNamespace.LightStem( stem );
	settings.surfaceLightPrefix	   = surfaceLightPrefix.c_str( );
	settings.skipProvisionalRamps  = skipProvisionalRamps;
	settings.renderModel	= withModel ? outputs[ 3 ].c_str( ) : NULL;
	brushSiblingIndex_t brushSiblings;
	idList<siblingUV_t> siblingMaterials;
	idList<brushProjection_t> projectedSurfaces;
	lwoFacetSelection_t facets;
	idList<bool>		nativeSurfaces;
	if ( brushWorld ) {
		nativeSurfaces.SetNum( bsp.RecordCount( LUMP_SURFACES ) );
		projectedSurfaces.SetNum( nativeSurfaces.Num( ) );
		settings.projectedSurfaces = &projectedSurfaces;
		for ( int i = 0; i < nativeSurfaces.Num( ); ++i ) {
			nativeSurfaces[ i ]	   = false;
			projectedSurfaces[ i ] = { -1, -1 };
		}
		siblingMaterials.SetNum( materialCount );
		for ( int shader = 0; shader < materialCount; ++shader ) {
			const idMaterial *material =
				materials[ shader ] != NULL ? declManager->FindMaterial( materials[ shader ], false ) : NULL;
			siblingMaterials[ shader ] = SiblingMaterialUV( material );
		}
		if ( !brushSiblings.Build( bsp, modelIndex, siblingMaterials.Ptr( ),
								   settings.geometry.limits.maximumReferences ) ) {
			return false;
		}
		settings.brushSiblings		= &brushSiblings;
		settings.brushTextureMatrix = TexturedBrushSide;
		settings.terrainBlends		 = terrainBlends;
		settings.entityTextureMatrix = EntityTextureMatrix;
		settings.nonBlockingFace	= NonBlockingFace;
		settings.brushMaterials		= materials;
		if ( bakedSurfaces ) {
			for ( int i = 0; i < bakedSurfaces->Num( ); ++i ) {
				nativeSurfaces[ ( *bakedSurfaces )[ i ] ] = true;
			}
		}
		if ( sunShafts.Num( ) ) {
			common->Printf( "jkxQ3Convert: replaced %d dust surfaces with window sunlight\n", sunShafts.Num( ) );
			for ( int i = 0; i < sunShafts.Num( ); ++i ) {
				nativeSurfaces[ sunShafts[ i ] ] = true;
			}
		}
		settings.nativeSurfaces		= &nativeSurfaces;
	}
	mapReport_t materialReport;
	mapReport_t mapReport;
	mapReport_t entityReport;
	idList<bool> sprites;
	if ( withModel && materials != NULL ) {
		sprites.SetNum( materialCount );
		for ( int i = 0; i < materialCount; ++i ) {
			const idMaterial *material =
				materials[ i ] != NULL ? declManager->FindMaterial( materials[ i ], false ) : NULL;
			sprites[ i ] = material != NULL && material->Deform( ) == DFRM_SPRITE;
		}
	}
	if ( brushWorld && withModel && modelIndex == 0 &&
		 !brushSiblings.IndexWorldDraws( bsp, settings, sprites, settings.geometry.limits.maximumReferences ) ) {
		return false;
	}
	idList<bool> skipFaces;
	int			 compiledFaces = 0;
	lwoReport_t modelReport;
	bool		 success	  = true;
	bool		 created[ 7 ] = { };
	for ( int i = 0; i < count && success; ++i ) {
		if ( ( i == 4 && !hasScript ) || ( i == 3 && !mapReport.requiresRenderModel ) ||
			 ( i == 6 && !compiledFaces ) ) {
			continue;
		}
		idFileLocal file( fileSystem->OpenFileWrite( pending[ i ] ) );
		if ( static_cast<idFile *>( file ) == NULL ) {
			common->Warning( "jkxQ3Convert: cannot open pending output %s", pending[ i ].c_str( ) );
			success = false;
			break;
		}
		created[ i ]		 = true;
		settings.outputLimit = remainingOutput;
		if ( i == 0 ) {
			success = WriteCollisionMaterials( *static_cast<idFile *>( file ), settings, materialReport );
			settings.geometry.limits.maximumReferences -= materialReport.references;
		} else if ( i == 1 ) {
			idFile_Memory buffer;
			idFile &destination = rules.finalEdits ? static_cast<idFile &>( buffer ) : *static_cast<idFile *>( file );
			success				= WriteMap( bsp, modelIndex, destination, settings, mapReport );
			if ( success && !settings.multiplayerArena && modelIndex == 0 ) {
				const int *counts = mapReport.encounters;
				common->Printf( "jkxQ3Convert: encounter sources eligible %d cinematic %d carrier %d protected %d "
								"repeat %d objective %d script %d unsupported %d\n",
								counts[ ENCOUNTER_ELIGIBLE ], counts[ ENCOUNTER_CINEMATIC ], counts[ ENCOUNTER_CARRIER ],
								counts[ ENCOUNTER_PROTECTED ], counts[ ENCOUNTER_REPEAT ], counts[ ENCOUNTER_OBJECTIVE ],
								counts[ ENCOUNTER_SCRIPT ], counts[ ENCOUNTER_UNSUPPORTED ] );
				common->Printf( "jkxQ3Convert: encounter floors rejected %d, additional slots per tier %d %d %d\n",
								mapReport.unsupportedFloors, mapReport.formationSlots[ 0 ],
								mapReport.formationSlots[ 1 ], mapReport.formationSlots[ 2 ] );
			}
			if ( success && ( mapReport.vehicleCount || mapReport.deferredVehicles ) ) {
				common->Printf( "jkxQ3Convert: mobile actors %d deferred %d\n", mapReport.vehicleCount,
								mapReport.deferredVehicles );
			}
			if ( success ) {
				settings.geometry.limits.maximumReferences -= mapReport.references;
			}
			if ( success && brushWorld && withModel && modelIndex == 0 ) {
				const uint64_t beforeSelection = settings.geometry.limits.maximumReferences;
				success = SelectCompiledFaces( bsp, brushSiblings, settings, sprites, skipFaces, compiledFaces, facets,
											   settings.geometry.limits.maximumReferences );
				if ( !success ) {
					common->Warning(
						"jkxQ3Convert: compiled face selection failed for %s (%llu of %llu references left)", stem,
						static_cast<unsigned long long>( settings.geometry.limits.maximumReferences ),
						static_cast<unsigned long long>( beforeSelection ) );
				}
				if ( success && compiledFaces ) {
					const idStr entity =
						va( "\n{\n\"classname\" \"func_static\"\n\"name\" \"q3_compiled_faces\"\n"
							"\"model\" \"%s\"\n\"origin\" \"0 0 0\"\n\"inline\" \"1\"\n\"noFlood\" \"1\"\n"
							"\"solid\" \"0\"\n\"noclipmodel\" \"1\"\n}\n",
							outputs[ 6 ].c_str( ) );
					success = uint64_t( entity.Length( ) ) <= remainingOutput - mapReport.bytesWritten &&
							  destination.Write( entity.c_str( ), entity.Length( ) ) == entity.Length( );
					mapReport.bytesWritten += entity.Length( );
				}
			}
			if ( success && bakedEntities != NULL ) {
				const int length = bakedEntities->Length( );
				success			 = uint64_t( length ) <= remainingOutput - mapReport.bytesWritten &&
								   destination.Write( bakedEntities->c_str( ), length ) == length;
				mapReport.bytesWritten += length;
			}
			if ( success && campaign != NULL && !campaign->ambienceEntities.IsEmpty( ) ) {
				const int length = campaign->ambienceEntities.Length( );
				success			 = uint64_t( length ) <= remainingOutput - mapReport.bytesWritten &&
								   destination.Write( campaign->ambienceEntities.c_str( ), length ) == length;
				mapReport.bytesWritten += length;
			}
			if ( success && rules.finalEdits ) {
				idStr result;
				success				   = ApplyMapRules( rules, buffer.GetDataPtr( ), buffer.Length( ), result ) &&
										 uint64_t( result.Length( ) ) <= remainingOutput &&
										 file->Write( result.c_str( ), result.Length( ) ) == result.Length( );
				mapReport.bytesWritten = result.Length( );
			}

		} else if ( i == 2 ) {
			success = WriteEntityProvenance( *static_cast<idFile *>( file ), settings, entityReport );
			settings.geometry.limits.maximumReferences -= entityReport.references;
		} else if ( i == 5 ) {
			bspModel_t world   = { };
			success			   = bsp.ReadModel( modelIndex, world );
			const char *header = "surface\ttype\tmaterial\ttriangles\tbrush\tside\twave\tuv\tstatus\n";
			success			   = success && file->Write( header, strlen( header ) ) == int( strlen( header ) );
			int shaft		   = 0;
			for ( int j = world.firstSurface; success && j < world.firstSurface + world.surfaceCount; ++j ) {
				bspSurface_t surface;
				bspShader_t	 shader;
				success = bsp.ReadSurface( j, surface ) && bsp.ReadShader( surface.shader, shader );
				if ( !success ) {
					break;
				}
				const char *status = "brush-fragment-discarded";
				if ( shaft < sunShafts.Num( ) && sunShafts[ shaft ] == j ) {
					status = "replaced-by-sun";
					++shaft;
				} else if ( compiledFaces && !skipFaces[ j ] ) {
					status = facets.offsets[ j ] >= 0					  ? "compiled-partial"
							 : brushSiblings.SharedDraw( j )			  ? "compiled-shared"
							 : brushSiblings.IsPane( j )				  ? "compiled-pane"
							 : brushSiblings.WorldDraw( j )				  ? "compiled-brush"
							 : !idStr::Icmpn( shader.name, "models/", 7 ) ? "compiled-model"
																		  : "compiled-curve";
				} else if ( nativeSurfaces[ j ] ) {
					status = "native-or-empty";
				} else if ( surface.type == MST_FLARE || ( shader.surfaceFlags & raven::SURF_NODRAW ) ||
							( ( shader.contents & raven::CONTENTS_FOG ) && materials[ surface.shader ] == NULL ) ) {
					status = "non-drawing";
				} else if ( surface.type == MST_TRIANGLE_SOUP ) {
					status = "baked-mesh";
				} else if ( surface.type != MST_PLANAR ) {
					status = "unhandled-nonmodel";
				}
				const idStr line = va(
					"%d\t%d\t%s\t%d\t%d\t%d\t%d\t%s\t%s\n", j, int( surface.type ), shader.name, surface.indexCount / 3,
					brushSiblings.Brush( j ), brushSiblings.Side( j ), brushSiblings.Depth( j ),
					siblingMaterials[ surface.shader ] == SIBLING_UV_REPEAT ? "repeat" : "exact", status );
				success = uint64_t( file->Tell( ) ) + line.Length( ) <= remainingOutput &&
						  file->Write( line.c_str( ), line.Length( ) ) == line.Length( );
			}
		} else if ( i == 4 ) {
			const int length = campaign->script.Length( );
			success			 = uint64_t( length ) <= remainingOutput &&
							   file->Write( campaign->script.GetDataPtr( ), length ) == length;
		} else {
			lwoSettings_t modelSettings;
			modelSettings.geometry			= settings.geometry;
			modelSettings.materialNames		= materials;
			modelSettings.materialNameCount = materialCount;
			modelSettings.spriteMaterials	= sprites.Ptr( );
			modelSettings.facets			= i == 6 ? &facets : NULL;
			modelSettings.nativeSurfaces	= i == 6 ? &skipFaces : settings.nativeSurfaces;
			modelSettings.triangleSoupOnly	= brushWorld && i != 6;
			modelSettings.omitFogBoundaries = materials != NULL;
			modelSettings.outputLimit		= remainingOutput;
			success = WriteLwoModel( bsp, modelIndex, *static_cast<idFile *>( file ), modelSettings, modelReport );
			if ( success ) {
				settings.geometry.limits.maximumReferences -= modelReport.references;
			}
		}
		if ( success ) {
			remainingOutput -= i == 0	? materialReport.bytesWritten
							   : i == 1 ? mapReport.bytesWritten
							   : i == 2 ? entityReport.bytesWritten
							   : i == 3 ? modelReport.bytesWritten
										: uint64_t( file->Tell( ) );
			success = file->Sync( );
		}
		if ( !success ) {
			common->Warning( "jkxQ3Convert: failed writing %s (%llu references left)", outputs[ i ].c_str( ),
							 static_cast<unsigned long long>( settings.geometry.limits.maximumReferences ) );
		}
	}
	if ( success && projectorAreas != NULL ) {
		idMapFile generated;
		if ( !generated.Parse( pending[ 1 ], true, false, false ) ) {
			common->Warning( "jkxQ3Convert: cannot parse pending native map for area verification: %s",
							 pending[ 1 ].c_str( ) );
			success = false;
		} else if ( generated.GetGeometryCRC( ) != projectorMapCRC ) {
			common->Warning( "jkxQ3Convert: generated map geometry does not match the native PROC (%u versus %u)",
							 generated.GetGeometryCRC( ), projectorMapCRC );
			success = false;
		}
	}
	// Multiplayer clients resolve dynamically spawned brush models by entityDef index.
	// Publish the definitions before promoting their map so a collision rolls back the scene.
	if ( success && asteroidDefs.Length( ) > 0 && sceneFiles ) {
		const idStr path = idStr( "def/" ) + outputNamespace.assets + "_" + stem + "_asteroids.def";
		success =
			PublishSceneMedia( path, asteroidDefs.GetDataPtr( ), asteroidDefs.Length( ), remainingOutput, *sceneFiles );
		if ( !success ) {
			common->Warning( "jkxQ3Convert: could not publish asteroid templates %s", path.c_str( ) );
		}
	}
	bool promoted[ 7 ] = { };
	for ( int i = 0; i < count && success; ++i ) {
		if ( ( i == 4 && !hasScript ) || ( i == 3 && !mapReport.requiresRenderModel ) ||
			 ( i == 6 && !compiledFaces ) ) {
			continue;
		}
		success = fileSystem->PromoteFile( pending[ i ], outputs[ i ] );
		if ( !success ) {
			common->Warning( "jkxQ3Convert: failed promoting %s", pending[ i ].c_str( ) );
		}
		if ( success ) {
			promoted[ i ] = true;
		}
	}
	if ( success ) {
		success = DeclManager_RegisterFile( outputs[ 0 ], DECL_MATERIAL );
		if ( !success ) {
			common->Warning( "jkxQ3Convert: generated map material file could not be registered" );
		}
	}
	if ( !success ) {
		for ( int i = 0; i < count; ++i ) {
			if ( created[ i ] ) {
				fileSystem->RemoveFileChecked( pending[ i ] );
			}
		}
		for ( int i = 0; i < count; ++i ) {
			if ( promoted[ i ] ) {
				fileSystem->RemoveFileChecked( outputs[ i ] );
			}
		}
		if ( modelReport.error == LWO_BAD_SPRITE ) {
			common->Warning( "jkxQ3Convert: source surface %d is not a supported billboard quad",
							 modelReport.geometry.sourceIndex );
		}
		common->Warning(
			"jkxQ3Convert: native map export failed (materials %d, map %d, geometry %d, entities %d, model %d)",
			int( materialReport.error ), int( mapReport.error ), int( mapReport.geometry.error ),
			int( entityReport.error ), int( modelReport.error ) );
		if ( mapReport.failedRunner >= 0 ) {
			common->Warning( "jkxQ3Convert: could not write runner for source entity %d", mapReport.failedRunner );
		}
		if ( mapReport.failedLightEntity >= 0 ) {
			common->Warning(
				"jkxQ3Convert: light trim trace failed at source light %d (sample/work limit, cancellation "
				"or invalid BSP)",
				mapReport.failedLightEntity );
		}
		return false;
	}
	if ( pointTrim != NULL ) {
		common->Printf( "jkxQ3Convert: trimmed %d point lights with %llu %s rays\n", mapReport.trimmedPointLights,
						static_cast<unsigned long long>( mapReport.pointRays ),
						worldTriangles != NULL ? "combined brush/triangle" : "world-brush" );
	}
	if ( groupPoints ) {
		common->Printf( "jkxQ3Convert: assigned %d overlapping authored lights to the subgroup\n",
						mapReport.groupedAuthoredLights );
	}
	if ( spotTrim != NULL ) {
		common->Printf( "jkxQ3Convert: trimmed %d spotlights (%d tilted caps) with %llu world-brush rays\n",
						mapReport.trimmedSpotlights, mapReport.tiltedSpotlights,
						static_cast<unsigned long long>( mapReport.spotlightRays ) );
	}
	if ( projectorAreas != NULL ) {
		common->Printf( "jkxQ3Convert: native areas trimmed %d spotlight volumes\n", mapReport.areaTrimmedSpotlights );
	}
	if ( bakeOnlyPoints ) {
		common->Printf( "jkxQ3Convert: tagged %d static point lights for grid capture only\n",
						mapReport.bakeOnlyPointLights );
	}
	if ( mapReport.structuralBrushes > 0 ) {
		common->Printf( "jkxQ3Convert: reconstructed %d structural brushes from source BSP leaves\n",
						mapReport.structuralBrushes );
	}
	if ( settings.retainedLights != NULL ) {
		common->Printf( "jkxQ3Convert: emitted %d retained source lights\n", mapReport.retainedLights );
	}
	common->Printf( "jkxQ3Convert: wrote %s (%d brushes: %d opaque, %d non-opaque solid, %d filtered)\n",
					outputs[ 1 ].c_str( ), mapReport.brushes, mapReport.opaqueBrushes, mapReport.nonOpaqueBrushes,
					mapReport.filteredBrushes );
	common->Printf( "jkxQ3Convert: %d non-collision brushes, %d source portal volumes reported; native portals, "
					"surface collision, campaign entities and material conversion remain unqualified.\n",
					mapReport.nonCollisionBrushes, mapReport.sourceAreaPortals );
	common->Printf(
		"jkxQ3Convert: retained %d source entities / %d ordered pairs in %s; exported %d player-start markers.\n",
		entities.Count( ), entities.PairCount( ), outputs[ 2 ].c_str( ), mapReport.playerStarts );
	return true;
}

static uint64_t PathMemory( const idList<idStr> &paths ) {
	uint64_t memory = uint64_t( paths.NumAllocated( ) ) * sizeof( idStr );
	for ( int i = 0; i < paths.Num( ); ++i ) {
		memory += uint64_t( paths[ i ].Allocated( ) );
	}
	return memory;
}
