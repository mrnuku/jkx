// Copyright (C) 2026 JKX
// A shader lump includes compiler bevels and collision-only brush sides.
// Only rendered surfaces request image stages from the material exporter.
static bool NeedsSceneMaterial( const bspSurface_t &surface, const bspShader_t &shader ) {
	return surface.type != MST_FLARE && ( shader.surfaceFlags & raven::SURF_NODRAW ) == 0 &&
		   ( surface.type == MST_PATCH || surface.indexCount > 0 );
}

// RB_SurfaceFlare draws a billboard, not a triangle surface. Keep these out
// of the collision and baked-light meshes even when a shader is shared.
static bool ExportSceneFlares( const bspView_t &bsp, const bspModel_t &model, const char *stem, assetSet_t &assets,
							   const shaderLibrary_t &library, uint64_t held, const bspSettings_t &limits,
							   uint64_t &work, uint64_t &output, uint64_t &imageWork, idList<idStr> &owned,
							   idStr &entities ) {
	struct sceneFlare_t {
		idStr material;
		float radius = -1;
	};

	const int count = bsp.RecordCount( LUMP_SHADERS );
	held += uint64_t( count ) * sizeof( sceneFlare_t );
	if ( held + assets.MemoryBytes( ) >= limits.memoryLimit || uint64_t( count + model.surfaceCount ) > work ) {
		return false;
	}
	work -= count + model.surfaceCount;
	idList<sceneFlare_t> flares;
	flares.SetNum( count );
	for ( int i = 0; i < model.surfaceCount; ++i ) {
		const int	 index = model.firstSurface + i;
		bspSurface_t surface;
		if ( !bsp.ReadSurface( index, surface ) ) {
			return false;
		}
		if ( surface.type != MST_FLARE ) {
			continue;
		}
		sceneFlare_t &flare = flares[ surface.shader ];
		if ( flare.radius < 0 ) {
			flare.radius = 0;
			bspShader_t shader;
			if ( !bsp.ReadShader( surface.shader, shader ) ) {
				return false;
			}
			const libraryDefinition_t *definition = library.Definition( library.Find( shader.name ) );
			const libraryFile_t		  *file		  = definition ? library.File( definition->file ) : NULL;
			const shaderRecord_t	  *record	  = file ? file->view.Shader( definition->shader ) : NULL;
			if ( !record || record->stageCount != 1 ) {
				continue;
			}
			const shaderStage_t *stage = file->view.Stage( record->firstStage );
			if ( uint64_t( stage->directiveCount ) > work ) {
				return false;
			}
			work -= stage->directiveCount;
			bool wave	= false;
			bool portal = false;
			for ( int j = 0; j < stage->directiveCount; ++j ) {
				const shaderDirective_t *directive = file->view.Directive( stage->firstDirective + j );
				const int				 key	   = directive->firstToken;
				if ( directive->tokenCount >= 2 ) {
					wave |= file->view.Equal( key, "rgbGen" ) && file->view.Equal( key + 1, "wave" );
					portal |= file->view.Equal( key, "alphaGen" ) && file->view.Equal( key + 1, "portal" );
				}
			}
			if ( !wave || !portal ) {
				continue;
			}
			const idStr materialStem = idStr( stem ) + va( "_flare%d", surface.shader );
			if ( !ExportMaterial( assets, file->view, file->bytes, definition->shader,
								  held - file->view.MemoryBytes( ) - uint64_t( file->bytes.NumAllocated( ) ),
								  materialStem, flare.material, owned, work, output, imageWork, NULL, &shader, false,
								  NULL, false, false, false, false, false, false, false, NULL, NULL, false,
								  &flare.radius ) ) {
				return false;
			}
			held += flare.material.Allocated( );
		}
		if ( flare.radius <= 0 ) {
			continue;
		}
		float origin[ 3 ];
		if ( !bsp.ReadFlareOrigin( index, origin ) ) {
			return false;
		}
		const idStr text = va( "{\n\"classname\" \"func_static\"\n\"name\" \"q3_flare_%d\"\n"
							   "\"origin\" \"%.9g %.9g %.9g\"\n\"model\" \"_sprite\"\n\"shader\" \"%s\"\n"
							   "\"shaderParm8\" \"%.9g\"\n\"shaderParm9\" \"%.9g\"\n"
							   "\"shaderParm10\" \"512\"\n\"shaderParm11\" \"5\"\n"
							   "\"solid\" \"0\"\n\"noclipmodel\" \"1\"\n\"noshadows\" \"1\"\n}\n",
							   index, origin[ 0 ], origin[ 1 ], origin[ 2 ], flare.material.c_str( ), flare.radius * 2,
							   flare.radius * 2 );
		const uint64_t length = uint64_t( entities.Length( ) ) + text.Length( );
		if ( length > output || held + assets.MemoryBytes( ) + length >= limits.memoryLimit ) {
			return false;
		}
		entities += text;
	}
	return true;
}

// Published map text carries the spawner's role, while the cast definitions
// own attachments. Refresh the role alone, leaving geometry and other keys intact.
static bool ExportCastBindings( const char *stem, const campaignRunners_t &campaign ) {
	const idStr base   = idStr( "maps/" ) + outputNamespace.maps + "/" + stem;
	const idStr source = base + ".map";
	const int	size   = fileSystem->ReadFile( source, NULL );
	if ( size <= 0 || size > 64 * 1024 * 1024 ) {
		return false;
	}
	void	 *bytes = NULL;
	const int count = fileSystem->ReadFile( source, &bytes );
	if ( !bytes ) {
		return false;
	}
	idStr text;
	if ( count == size && !memchr( bytes, 0, size ) ) {
		text.Append( static_cast<const char *>( bytes ), size );
	}
	fileSystem->FreeFile( bytes );
	if ( text.Length( ) != size ) {
		return false;
	}
	mapRules_t rules;
	if ( !ReadMapRules( idStr( outputNamespace.assets ) + "/" + outputNamespace.RuleStem( stem ), rules ) ) {
		return false;
	}

	int						   bindings = 0;
	for ( int i = 0; i < campaign.entries.Num( ); ++i ) {
		const mapScriptRunner_t &actor = campaign.entries[ i ];
		if ( actor.actorSpawnCombat || !actor.actorSpawnDef[ 0 ] ) {
			continue;
		}
		const idStr header = va( "{\n\"classname\" \"cinematic_actor_spawner\"\n"
								 "\"name\" \"q3_cinematic_actor_spawner_%d\"\n\"q3_source_entity\" \"%d\"\n",
								 actor.sourceEntity, actor.sourceEntity );
		const int	start  = text.Find( header );
		if ( start < 0 || text.Find( header, true, start + header.Length( ) ) >= 0 ) {
			return false;
		}
		const int	end	   = text.Find( "\n}", true, start );
		const idStr key	   = va( "\n\"spawn_actor_alias\" \"%s\"\n\"def_spawn_actor\" \"", actor.scriptTargetName );
		const int	offset = text.Find( key, true, start );
		if ( offset < 0 || offset >= end ) {
			return false;
		}
		const int value = offset + key.Length( );
		const int after = text.Find( '"', value );
		if ( after <= value || after >= end ) {
			return false;
		}
		const idStr oldRole = text.Mid( value, after - value );
		if ( oldRole != actor.actorSpawnDef ) {
			// Only the audited equipment-only distinction is safe to refresh.
			bool allowed = ( actor.actorSpawnFlags & 1 ) && oldRole.Length( ) >= 6 && oldRole.Right( 6 ) == "tavion" &&
						   oldRole + "_scepter" == actor.actorSpawnDef;
			for ( int j = 0; j < rules.entries.Num( ); ++j ) {
				const mapRule_t &rule = rules.entries[ j ];
				if ( rule.kind == "cast" && oldRole == rule.set.GetString( "refreshFrom" ) &&
					 !idStr::Cmp( actor.actorSpawnDef, rule.set.GetString( "def" ) ) ) {
					allowed = true;
					break;
				}
			}
			if ( !allowed || idStr::Cmpn( actor.actorSpawnDef, oldRole, oldRole.Length( ) ) ) {
				return false;
			}
			text.Insert( actor.actorSpawnDef + oldRole.Length( ), after );
		}
		++bindings;
	}
	const idStr output	= base + ".cast";
	const idStr pending = output + ".pending";
	if ( !bindings || fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( pending, NULL ) >= 0 ) {
		return false;
	}
	bool written;
	{
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		written = static_cast<idFile *>( file ) != NULL &&
				  file->Write( text.c_str( ), text.Length( ) ) == text.Length( ) && file->Sync( );
	}
	if ( !written || !fileSystem->PromoteFile( pending, output ) ) {
		fileSystem->RemoveFileChecked( pending );
		return false;
	}
	common->Printf( "jkxQ3Convert: refreshed %d cast bindings in %s\n", bindings, output.c_str( ) );
	return true;
}

#include "Q3Remap.inl"
static bool ExportWeatherMedia( const bspView_t &bsp, const char *stem, bool multiplayer, assetSet_t &assets,
								idStr names[ WEATHER_BINDINGS ], uint64_t held, uint64_t &work, uint64_t &output,
								idList<idStr> &owned );

static bool BuildSightGrid( const bspView_t &bsp, const bspSettings_t &limits, const char *stem, idFile_Memory &file );

// A standalone fight can have actors and tactical waypoints but no ICARUS
// program. Only request the JK2 runner imports when the BSP declares one.
static bool DiscoverCampaignRunners( const bspView_t &bsp, bool &runners ) {
	entityView_t entities;
	if ( !entities.Open( bsp ) ) {
		return false;
	}
	for ( int i = 0; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		if ( type && entities.Equal( *type, "target_scriptrunner" ) ) {
			runners = true;
			return true;
		}
		for ( int j = 0; j < entities.Entity( i )->pairCount; ++j ) {
			const entityPair_t &pair = *entities.Pair( i, j );
			if ( pair.value.length && pair.key.length > 6 &&
				 !idStr::Icmpn( entities.StringData( pair.key ) + pair.key.length - 6, "script", 6 ) ) {
				runners = true;
				return true;
			}
		}
	}
	return true;
}

// Preserve runner names and cue indices on script-only refresh. Every
// producer must contribute its assignments before computed callbacks link.
static bool FinishSceneScripts( const bspView_t &bsp, assetSet_t &assets, const char *stem, bool arena,
								campaignRunners_t &campaign, uint64_t &work ) {
	if ( !ReadStations( bsp, assets, stem, arena, campaign, work ) ||
		 !ReadBreakableModels( bsp, assets, stem, arena, campaign, work ) ||
		 !ReadWorldMovers( bsp, assets, stem, arena, campaign, work ) ||
		 ( !arena && ( !ReadCampaignKeys( bsp, assets, stem, campaign, work ) ||
					   !LinkCampaignEntityScripts( bsp, assets, stem, campaign, work ) ) ) ) {
		return false;
	}
	if ( !LinkCampaignSkips( assets, work, campaign, stem ) ||
		 !LinkMapBehaviors( bsp, assets, stem, arena, campaign, work ) ) {
		return false;
	}
	for ( int i = 0; i < campaign.installedSkips.Num( ); ++i ) {
		if ( !campaign.installedSkips[ i ].consumed ) {
			common->Warning( "jkxQ3Convert: stale installed skip %s", campaign.installedSkips[ i ].script.c_str( ) );
			return false;
		}
	}
	return arena || BindCampaignMotions( bsp, assets, campaign, work );
}

static bool BehaviorBindingsMatch( const char *stem, const idDict &programs ) {
	if ( !programs.FindKey( "__dynamic" ) ) {
		return true;
	}
	const idStr map	  = idStr( "maps/" ) + outputNamespace.maps + "/" + stem;
	const int	bytes = fileSystem->ReadFile( map + ".map", NULL );
	idMapFile	native;
	if ( bytes <= 0 || bytes > 128 * 1024 * 1024 || !native.Parse( map.c_str( ), true, false, false, true ) ||
		 !native.GetNumEntities( ) ) {
		return false;
	}
	const idDict &world = native.GetEntity( 0 )->epairs;
	for ( int i = 0; i < programs.GetNumKeyVals( ); ++i ) {
		const idKeyValue *entry = programs.GetKeyVal( i );
		if ( !entry->GetKey( ).Icmp( "__dynamic" ) ) {
			continue;
		}
		const idStr key = idStr( "scriptBinding_" ) + entry->GetKey( );
		if ( entry->GetValue( ).Cmp( world.GetString( key ) ) ) {
			return false;
		}
	}
	int installed = 0;
	for ( const idKeyValue *item = world.MatchPrefix( "scriptBinding_" ); item;
		  item					 = world.MatchPrefix( "scriptBinding_", item ) ) {
		++installed;
	}
	return installed == programs.GetNumKeyVals( ) - 1;
}

static void ExportLitScene( const bspView_t &original, const unsigned char *originalBytes, int modelIndex,
							const char *stem, const char *retailBase, const lightRaySettings_t *pointTrim,
							const lightRaySettings_t *spotTrim, bool emitSurfaces, bool groupPoints, bool emitRunners,
							const char *projectorProc, uint32_t projectorMapCRC, bool inlineWorld, bool bakeOnlyPoints,
							const char *baseExitStem, bool trimWorldTriangles, const idList<char> *refreshMap = NULL,
							bool allowKejimRamp = false, const char *refreshInputBase = NULL,
							const idMapFile *staticOccluderMap = NULL, uint64_t staticMapBytes = 0,
							const mapScriptRunner_t *refreshRamp = NULL, const char *playerDefinition = NULL,
							bool skipProvisionalRamps = false, const char *sourceBsp = NULL, bool captionsOnly = false,
							bool scriptOnly = false, bool brushWorld = false, bool castOnly = false,
							submap::variant_t variant = submap::DEFAULT_WORLD, int *siblings = NULL ) {
	submap::expansion_t selection;
	selection.selected = variant;
	mapRules_t	sceneRules;
	const idStr ruleKey = idStr( outputNamespace.academy ? "jk3/" : "jk2/" ) + outputNamespace.RuleStem( stem );
	if ( modelIndex == 0 && !ReadSourceRules( ruleKey, sceneRules, originalBytes, original.FileBytes( ) ) ) {
		return;
	}
	const mapEntry_t *level = modelIndex == 0 && !refreshMap && !captionsOnly && !scriptOnly && sourceBsp
								  ? FindMap( ruleKey, "sp", true )
								  : NULL;
	// Brush output describes geometry, not the presence of Outcast callbacks.
	// Let the source entities opt in to the same runner graph as campaign maps.
	const bool campaignScene = level && !level->derived && idStr::Cmp( level->options, "brush_world" );
	if ( level && !level->derived && !outputNamespace.academy && !emitRunners &&
		 !DiscoverCampaignRunners( original, emitRunners ) ) {
		common->Warning( "jkxQ3Convert: could not read campaign dependencies for %s", sourceBsp );
		return;
	}
	if ( campaignScene && !outputNamespace.academy && !playerDefinition ) {
		playerDefinition = "player_kyle";
	}
	idList<unsigned char> expanded;
	bspView_t			  bsp = original;
	if ( outputNamespace.academy && modelIndex == 0 &&
		 !ExpandSubmaps( original, originalBytes, retailBase, sourceBsp, bsp, expanded, selection ) ) {
		common->Warning( "jkxQ3Convert: could not expand Academy submaps for %s", stem );
		return;
	}
	const unsigned char *bytes = expanded.Num( ) ? expanded.Ptr( ) : originalBytes;
	if ( emitRunners && playerDefinition != NULL ) {
		const bool bryarOnly = idStr::Cmp( playerDefinition, "player_bryar" ) == 0;
		if ( !HasPlayerBryarSceneBundle( ) || ( !bryarOnly && !HasPlayerE11SceneBundle( ) ) ) {
			return;
		}
		if ( idStr::Cmp( playerDefinition, "player_kyle" ) == 0 &&
			 fileSystem->ReadFile( "def/kyle_presentation.def", NULL ) <= 0 ) {
			common->Warning( "jkxQ3Convert: run jk2-kyle-presentation before selecting Kyle" );
			return;
		}
	}
	bspModel_t model;
	if ( !bsp.ReadModel( modelIndex, model ) ) {
		return;
	}
	const int	   shaderCount = bsp.RecordCount( LUMP_SHADERS );
	const uint64_t tableBudget =
		uint64_t( shaderCount + 16 ) *
		( sizeof( idStr ) * 2 + sizeof( const char * ) + sizeof( int ) * 2 + sizeof( sceneAlphaProof_t ) +
		  sizeof( sceneVertexLight_t ) + sizeof( bool ) + ( trimWorldTriangles ? sizeof( bool ) : 0 ) );
	const uint64_t fogBudget = uint64_t( 1024 + 16 ) * sizeof( mapFog_t );
	const uint64_t baseHeld =
		uint64_t( original.FileBytes( ) ) + expanded.NumAllocated( ) + tableBudget + fogBudget + staticMapBytes +
		uint64_t( MAX_SCENE_SUNS + MAX_SCENE_SKY_FILLS + 16 ) * sizeof( sunLight_t ) + 262144 +
		( emitSurfaces ? uint64_t( shaderCount + 16 ) * sizeof( surfaceEmission_t ) * ( refreshMap == NULL ? 2 : 1 ) +
							 uint64_t( MAX_SURFACE_LIGHTS + 16 ) * sizeof( mapSurfaceLight_t )
					   : 0 ) +
		( emitRunners ? RUNNER_SCRATCH_BYTES : 0 ) +
		( refreshMap != NULL ? uint64_t( refreshMap->NumAllocated( ) ) : 0 );
	idFile_Memory waypoints;
	if ( captionsOnly || scriptOnly ) {
		assetSet_t		  assets;
		campaignRunners_t campaign;
		campaign.playerDefinition = playerDefinition;
		bspSettings_t captionLimits;
		uint64_t	  work = captionLimits.maximumReferences;
		idStrList	  owned;
		if ( !OpenSources( retailBase, assets, captionLimits ) ||
			 assets.MemoryBytes( ) + RUNNER_SCRATCH_BYTES + uint64_t( bsp.FileBytes( ) ) >=
				 captionLimits.memoryLimit ) {
			common->Warning( "jkxQ3Convert: scene script inputs unavailable or over budget" );
			return;
		}
		bool prepared;
		if ( scriptOnly && outputNamespace.academy ) {
			idList<skipBinding_t> bindings;
			const idStr			  map	= idStr( "maps/" ) + outputNamespace.maps + "/" + stem;
			const int			  bytes = castOnly ? -1 : fileSystem->ReadFile( map + ".map", NULL );
			if ( bytes >= 0 ) {
				idMapFile native;
				if ( !bytes || bytes > 128 * 1024 * 1024 || !native.Parse( map.c_str( ), true, false, false, true ) ) {
					common->Warning( "jkxQ3Convert: cannot read installed callbacks from %s", map.c_str( ) );
					return;
				}
				for ( int i = 0; i < native.GetNumEntities( ); i++ ) {
					const idDict &args = native.GetEntity( i )->epairs;
					if ( !idStr::Icmp( args.GetString( "classname" ), "script_runner" ) &&
						 args.FindKey( "q3_source_parent_entity" ) &&
						 !AddSkipBinding( bindings, args.GetString( "q3_source_parent_entity" ),
										  args.GetString( "source_script" ), args.GetString( "function" ) ) ) {
						common->Warning( "jkxQ3Convert: invalid or ambiguous installed skip %s",
										 args.GetString( "name" ) );
						return;
					}
				}
			}
			arena_t arena;
			prepared = ReadMultiplayerArena( assets, original, originalBytes, sourceBsp, arena, waypoints ) &&
					   arena.longName.IsEmpty( ) &&
					   ReadAcademyScenery( bsp, assets, stem, arena, campaign, work, bytes >= 0 ? &bindings : NULL );
		} else {
			prepared = PrepareCampaignRunners( bsp, assets,
											   captionLimits.memoryLimit - assets.MemoryBytes( ) - RUNNER_SCRATCH_BYTES,
											   work, stem, baseExitStem, campaign );
		}
		if ( prepared && !castOnly && ( scriptOnly || campaign.behaviorSources.Dynamic( ) ) ) {
			prepared = FinishSceneScripts( bsp, assets, stem, false, campaign, work );
			if ( prepared && scriptOnly && !BehaviorBindingsMatch( stem, campaign.behaviorPrograms ) ) {
				common->Warning( "jkxQ3Convert: regenerate map and script together for changed behavior bindings on %s",
								 stem );
				return;
			}
		}
		if ( !prepared ||
			 ( captionsOnly && !ExportJK2SceneCaptions( assets, sourceBsp, stem, campaign.sounds, owned ) ) ) {
			for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
				fileSystem->RemoveFileChecked( owned[ i ] );
			}
			common->Warning( "jkxQ3Convert: scene script preparation or caption export failed" );
		} else if ( castOnly ) {
			if ( !ExportCastBindings( stem, campaign ) ) {
				common->Warning( "jkxQ3Convert: failed to verify cinematic cast bindings" );
			}
		} else if ( scriptOnly ) {
			const idStr output	= idStr( "maps/" ) + outputNamespace.maps + "/" + stem + ".script";
			const idStr pending = output + ".pending";
			const int	length	= campaign.script.Length( );
			bool		written = false;
			if ( length > 0 ) {
				idFileLocal file( fileSystem->OpenFileWrite( pending ) );
				written = static_cast<idFile *>( file ) != NULL &&
						  file->Write( campaign.script.GetDataPtr( ), length ) == length && file->Sync( );
			}
			if ( !written || !fileSystem->PromoteFile( pending, output ) ) {
				fileSystem->RemoveFileChecked( pending );
				common->Warning( "jkxQ3Convert: failed to publish campaign script" );
			} else {
				common->Printf( "jkxQ3Convert: wrote campaign script %s (%d bytes)\n", output.c_str( ), length );
			}
		}
		return;
	}
	bspSettings_t  limits;
	if ( UsesDenseLightRays( pointTrim ) || UsesDenseLightRays( spotTrim ) ) {
		limits.maximumReferences = DENSE_LIGHT_TRACE_REFERENCE_LIMIT;
	}
	if ( baseHeld >= limits.memoryLimit || strlen( stem ) > 200 ) {
		common->Warning( "jkxQ3Convert: scene input/table budget or material namespace limit exceeded" );
		return;
	}
	limits.memoryLimit -= size_t( baseHeld );
	procAreaView_t projectorAreas;
	if ( projectorProc != NULL ) {
		idFileLocal			 file( refreshMap != NULL ? fileSystem->OpenFileRead( projectorProc, false )
													  : fileSystem->OpenExplicitFileRead( projectorProc ) );
		procAreaDiagnostic_t diagnostic;
		idList<procAreaBounds_t> compiledBounds;
		if ( static_cast<idFile *>( file ) == NULL ||
			 !ReadProcAreas( *file, projectorMapCRC, limits, projectorAreas, diagnostic,
							 inlineWorld ? &compiledBounds : NULL ) ) {
			common->Warning( "jkxQ3Convert: cannot use native PROC '%s' (error %d)", projectorProc,
							 int( diagnostic.error ) );
			return;
		}
		if ( inlineWorld && !HasCompiledAreaGeometry( compiledBounds ) ) {
			common->Warning( "jkxQ3Convert: inline world requires compiled area geometry in '%s'; recompile the map",
							 projectorProc );
			return;
		}
		limits.memoryLimit -= size_t( projectorAreas.StorageBytes( ) );
		limits.maximumReferences -= uint64_t( file->Length( ) ) + projectorAreas.NodeCount( );
	}
	int			   areaTrimmedSurfaces = 0;
	const uint64_t initialWork = uint64_t( model.surfaceCount ) * 2 + uint64_t( shaderCount ) * 32;
	if ( initialWork > limits.maximumReferences ) {
		common->Warning( "jkxQ3Convert: scene material inventory exceeds work budget" );
		return;
	}
	uint64_t			 remainingWork	 = limits.maximumReferences - initialWork;
	uint64_t			 remainingOutput = 512u * 1024u * 1024u;
	uint64_t			 remainingImageWork = 512u * 1024u * 1024u;
	idList<idStr>		 names;
	idList<bool>					terrainBlends;
	idList<bool>			  opaqueOccluders;
	worldTriangleTrace_t	  worldTriangles;
	idList<idStr>		 implicitKeys;
	idList<const char *> bindings;
	idList<idStr>		 owned;
	idList<int>			 used;
	idList<mapPortal_t>				portals;
	idList<int>						surfaceKeys;
	idList<sceneAlphaProof_t> vertexAlphaProof;
	idList<sceneVertexLight_t>		vertexLighting;
	idList<mapFog_t>	 fogs;
	idList<sunLight_t>	 suns;
	idList<surfaceEmission_t> emissions;
	idList<surfaceEmission_t> skyEmissions;
	bool					  hasSkyEmission = false;
	bool							hasSceneSky	   = false;
	idList<mapSurfaceLight_t> surfaceLights;
	idList<surfaceOffsetOverride_t> surfaceOffsets;
	int								areaLimitedSetbacks	  = 0;
	int								setbackSurfaceCount	  = 0;
	int								wallAimedSurfaceCount = 0;
	if ( emitSurfaces && !skipProvisionalRamps &&
		 !ReadSurfaceOffsetOverrides( sourceBsp, bsp, bytes, surfaceOffsets ) ) {
		common->Warning( "jkxQ3Convert: invalid surface offset overrides for %s", sourceBsp );
		return;
	}
	int						   curvedSurfaceCount = 0;
	int						  maskedSurfaceCount = 0;
	idList<surfaceMaskImage_t> surfaceMasks;
	uint64_t				   surfaceMaskBytes = 0;
	bool					   supplementalGlow = false;
	if ( !outputNamespace.academy && modelIndex == 0 ) {
		for ( int i = 0; i < sceneRules.entries.Num( ); ++i ) {
			const mapRule_t &rule = sceneRules.entries[ i ];
			if ( rule.kind != "lighting" || !emitSurfaces || !sourceBsp ||
				 outputNamespace.Assets( "lights" ) != "lights/jk2/" ) {
				continue;
			}
			supplementalGlow = rule.set.GetBool( "supplemental" );
		}
	}
	idList<surfaceRectangleMask_t> rectangleMasks;
	int							   rectangleLightCount = 0;
	campaignRunners_t		  campaign;
	idList<mapVolumeCue_t>		   volumeCues;
	idList<mapRemap_t>			   remaps;
	idStr						   weatherMedia[ WEATHER_BINDINGS ];
	if ( emitSurfaces ) {
		emissions.SetNum( shaderCount );
		if ( refreshMap == NULL ) {
			skyEmissions.SetNum( shaderCount );
		}
	}
	names.SetNum( shaderCount );
	terrainBlends.SetNum( shaderCount );
	for ( int i = 0; i < shaderCount; ++i ) {
		terrainBlends[ i ] = false;
	}
	if ( trimWorldTriangles ) {
		opaqueOccluders.SetNum( shaderCount );
	}
	implicitKeys.SetNum( shaderCount );
	bindings.SetNum( shaderCount );
	used.SetNum( shaderCount );
	surfaceKeys.SetNum( shaderCount );
	for ( int i = 0; i < shaderCount; ++i ) {
		if ( trimWorldTriangles ) {
			opaqueOccluders[ i ] = false;
		}
		used[ i ]	  = 0;
		bindings[ i ] = NULL;
		bspShader_t shader;
		bsp.ReadShader( i, shader );
		surfaceKeys[ i ] = NativeSurfaceKey( NativeRavenSurface( shader.surfaceFlags ) );
	}
	for ( int i = 0; i < model.surfaceCount; ++i ) {
		bspSurface_t surface;
		bspShader_t	 shader;
		if ( !bsp.ReadSurface( model.firstSurface + i, surface ) || !bsp.ReadShader( surface.shader, shader ) ) {
			common->Warning( "jkxQ3Convert: invalid source material reference" );
			return;
		}
		if ( surface.type != MST_FLARE && surface.fog >= 0 ) {
			bspFog_t fog;
			if ( !bsp.ReadFog( surface.fog, fog ) ||
				 ( fog.brush != -1 &&
				   ( fog.brush < model.firstBrush || fog.brush - model.firstBrush >= model.brushCount ) ) ) {
				common->Warning( "jkxQ3Convert: source surface %d references fog outside the selected model",
								 model.firstSurface + i );
				return;
			}
		}
		if ( NeedsSceneMaterial( surface, shader ) ) {
			used[ surface.shader ] = ( shader.contents & raven::CONTENTS_FOG ) != 0 ? 2 : 1;
		}
	}
	if ( refreshRamp != NULL ) {
		const int rampSurfaces[] = { 13414, 13420 };
		for ( int i = 0; i < 2; ++i ) {
			bspSurface_t surface;
			bspShader_t	 shader;
			if ( !bsp.ReadSurface( rampSurfaces[ i ], surface ) || !bsp.ReadShader( surface.shader, shader ) ||
				 strcmp( shader.name, "textures/impdetention/light_white" ) != 0 ||
				 ( shader.surfaceFlags & raven::SURF_NODRAW ) != 0 || ( shader.contents & raven::CONTENTS_FOG ) != 0 ) {
				common->Warning( "jkxQ3Convert: unverified Kejim exit ramp surface material" );
				return;
			}
			used[ surface.shader ] = 1;
		}
	}
	bool	 success	 = true;
	int		 generated	 = 0;
	uint64_t nameStorage = 0;
	uint64_t keyStorage	 = 0;
	idStr	 bakedEntities;
	idList<int> bakedSurfaces;
	arena_t	 arena;
	bool		isArena = false;
	idStr		loadingKeys;
	{
		assetSet_t assets;
		if ( !OpenSources( retailBase, assets, limits ) ) {
			return;
		}
		if ( modelIndex == 0 && !emitRunners && !refreshMap && sourceBsp != NULL &&
			 !ReadMultiplayerArena( assets, original, originalBytes, sourceBsp, arena, waypoints ) ) {
			common->Warning( "jkxQ3Convert: could not read arena dependencies for %s", sourceBsp );
			return;
		}
		isArena = arena.Playable( );
		if ( modelIndex == 0 && !refreshMap && !isArena && !ReadCampaignLoading( assets, bsp, loadingKeys ) ) {
			common->Warning( "jkxQ3Convert: invalid campaign loading message for %s", stem );
			return;
		}
		if ( campaignScene && !isArena && !outputNamespace.academy &&
			 !ReadArenaWaypoints( assets, original, originalBytes, outputNamespace.RuleStem( stem ), waypoints ) ) {
			common->Warning( "jkxQ3Convert: failed to load campaign waypoints for %s", stem );
			return;
		}
		campaign.playerDefinition = playerDefinition;
		if ( emitRunners ) {
			if ( assets.MemoryBytes( ) >= limits.memoryLimit ||
				 !PrepareCampaignRunners( bsp, assets,
										  limits.memoryLimit - assets.MemoryBytes( ) + uint64_t( bsp.FileBytes( ) ),
										  remainingWork, stem, baseExitStem, campaign ) ) {
				common->Warning( "jkxQ3Convert: JK2 script runner preparation exceeded its input or resource limits" );
				return;
			}
		} else if ( !outputNamespace.academy && isArena &&
					!ReadOutcastArenaTriggers( bsp, assets, arena, campaign, remainingWork ) ) {
			common->Warning( "jkxQ3Convert: Outcast multiplayer trigger preparation failed" );
			return;
		} else if ( outputNamespace.academy && modelIndex == 0 && !refreshMap &&
					!ReadAcademyScenery( bsp, assets, stem, arena, campaign, remainingWork ) ) {
			common->Warning( "jkxQ3Convert: Academy scene preparation failed" );
			return;
		}
		if ( modelIndex == 0 && !refreshMap &&
			 !ReadArenaBreakables( bsp, assets, stem, !arena.longName.IsEmpty( ), campaign, remainingWork ) ) {
			common->Warning( "jkxQ3Convert: invalid multiplayer breakable brush" );
			return;
		}
		if ( modelIndex == 0 && !refreshMap &&
			 ( emitRunners || outputNamespace.academy || !arena.longName.IsEmpty( ) ) &&
			 !FinishSceneScripts( bsp, assets, stem, !arena.longName.IsEmpty( ), campaign, remainingWork ) ) {
			common->Warning( "jkxQ3Convert: invalid world mover configuration" );
			return;
		}
		if ( campaign.entries.Num( ) ) {
			for ( int i = 0; i < campaign.entries.Num( ); ++i ) {
				const int usableModel = campaign.entries[ i ].usableModel;
				if ( usableModel == 0 ) {
					continue;
				}
				bspModel_t usable;
				if ( !bsp.ReadModel( usableModel, usable ) || uint64_t( usable.surfaceCount ) > remainingWork ) {
					common->Warning( "jkxQ3Convert: usable model material inventory exceeded its limits" );
					return;
				}
				remainingWork -= uint64_t( usable.surfaceCount );
				for ( int surfaceIndex = 0; surfaceIndex < usable.surfaceCount; ++surfaceIndex ) {
					bspSurface_t surface;
					bspShader_t	 shader;
					if ( !bsp.ReadSurface( usable.firstSurface + surfaceIndex, surface ) ||
						 !bsp.ReadShader( surface.shader, shader ) ) {
						return;
					}
					if ( NeedsSceneMaterial( surface, shader ) ) {
						// Raven assigns fog from the draw surface's fogNum. Moving
						// water can have visible stages without a BSP fog volume.
						if ( surface.fog >= 0 && ( shader.contents & raven::CONTENTS_FOG ) != 0 ) {
							used[ surface.shader ] = 2;
						} else if ( !used[ surface.shader ] ) {
							used[ surface.shader ] = 1;
						}
					}
				}
			}
		}
		if ( refreshMap == NULL &&
			 !VerifySceneVertexAlpha( bsp, used, remainingWork, vertexAlphaProof, vertexLighting ) ) {
			common->Warning( "jkxQ3Convert: scene vertex-alpha proof exceeds its input or work budget" );
			return;
		}
		librarySettings_t librarySettings;
		librarySettings.shaders.limits					 = limits;
		librarySettings.shaders.limits.maximumReferences = remainingWork;
		shaderLibrary_t library;
		if ( !library.Open( assets, librarySettings ) ) {
			common->Warning( "jkxQ3Convert: scene shader library failed (%d, %s, line %d)",
							 int( library.Diagnostic( ).error ), library.Diagnostic( ).source.name,
							 library.Diagnostic( ).shader.line );
			return;
		}
		idList<int> exported;
		remainingWork -= library.Diagnostic( ).references;
		if ( uint64_t( library.Count( ) ) > remainingWork ) {
			common->Warning( "jkxQ3Convert: scene export table exceeds remaining work budget" );
			return;
		}
		remainingWork -= uint64_t( library.Count( ) );
		const uint64_t exportTableBudget = uint64_t( library.Count( ) + 16 ) * sizeof( int );
		if ( baseHeld + assets.MemoryBytes( ) + library.MemoryBytes( ) + exportTableBudget >=
			 bspSettings_t( ).memoryLimit ) {
			common->Warning( "jkxQ3Convert: scene shader tables exhaust working memory" );
			return;
		}
		materialSettings_t fogSettings;
		fogSettings.assumeZeroEntityTextureOffset = true;
		fogSettings.limits.memoryLimit -=
			size_t( baseHeld + assets.MemoryBytes( ) + library.MemoryBytes( ) + exportTableBudget );
		if ( refreshMap == NULL && !PrepareFogs( bsp, model, library, remainingWork, fogs ) ) {
			return;
		}
		exported.SetNum( library.Count( ) );
		shaderView_t		  implicitSource;
		idList<unsigned char> implicitBytes;
		idDict				  terrainImages;
		for ( int i = 0; i < exported.Num( ); ++i ) {
			exported[ i ] = -1;
		}
		for ( int i = 0; i < shaderCount && success; ++i ) {
			if ( used[ i ] == 0 ) {
				continue;
			}
			bspShader_t shader;
			bsp.ReadShader( i, shader );
			const int				   selected	  = library.Find( shader.name );
			const libraryDefinition_t *definition = library.Definition( selected );
			const libraryFile_t		  *file		  = definition != NULL ? library.File( definition->file ) : NULL;
			if ( used[ i ] == 2 ) {
				if ( refreshMap == NULL ) {
					bool bound = false;
					for ( int fog = 0; fog < fogs.Num( ) && remainingWork != 0; ++fog ) {
						--remainingWork;
						bspFog_t source;
						if ( !bsp.ReadFog( fogs[ fog ].sourceFog, source ) ) {
							return;
						}
						if ( idStr::Icmp( shader.name, source.shader ) == 0 ) {
							bound = true;
							break;
						}
						// R_LoadFogs binds a volume by brush. A different fog
						// shader on one side doesn't create a second volume.
						if ( outputNamespace.academy && source.brush >= 0 ) {
							bspBrush_t brush;
							if ( !bsp.ReadBrush( source.brush, brush ) ) {
								success = false;
								break;
							}
							for ( int side = 0; side < brush.sideCount && remainingWork; ++side ) {
								--remainingWork;
								bspBrushSide_t face;
								if ( !bsp.ReadBrushSide( brush.firstSide + side, face ) ) {
									success = false;
									break;
								}
								if ( face.shader == i ) {
									bound = true;
									break;
								}
							}
							if ( bound ) {
								break;
							}
						}
					}
					if ( !success || !bound ) {
						common->Warning( "jkxQ3Convert: fog boundary '%s' has no bound native volume", shader.name );
						success = false;
						break;
					}
				}
				const shaderRecord_t *record = file != NULL ? file->view.Shader( definition->shader ) : NULL;
				if ( record == NULL || record->stageCount == 0 ) {
					continue;
				}
				used[ i ] = 1;
			}
			hasSceneSky |= ( shader.surfaceFlags & ( raven::SURF_SKY | raven::SURF_NODRAW ) ) == raven::SURF_SKY;
			if ( refreshMap == NULL && modelIndex == 0 && file != NULL &&
				 ( shader.surfaceFlags & raven::SURF_SKY ) != 0 &&
				 !CollectSunLights( file->view, definition->shader, model, shader.name, remainingWork, suns ) ) {
				success = false;
				break;
			}
			if ( emitSurfaces && file != NULL ) {
				if ( ( shader.surfaceFlags & raven::SURF_SKY ) != 0 ) {
					if ( skyEmissions.Num( ) != 0 ) {
						if ( !ReadSurfaceEmission( assets, file->view, definition->shader, shader.name, fogSettings,
												   remainingWork, remainingImageWork, skyEmissions[ i ] ) ) {
							common->Warning( "jkxQ3Convert: invalid or unavailable sky surface emission for '%s'",
											 shader.name );
							success = false;
							break;
						}
						hasSkyEmission |= skyEmissions[ i ].intensity > 0;
					}
				} else if ( !ReadSurfaceEmission( assets, file->view, definition->shader, shader.name, fogSettings,
												  remainingWork, remainingImageWork, emissions[ i ] ) ) {
					common->Warning( "jkxQ3Convert: invalid or unavailable surface emission for '%s'", shader.name );
					success = false;
					break;
				}
			}
			if ( refreshMap != NULL ) {
				if ( trimWorldTriangles &&
					 !ClassifyTriangleOccluder( shader, library, fogSettings, remainingWork, opaqueOccluders[ i ] ) ) {
					success = false;
					break;
				}
				continue;
			}
			if ( definition == NULL ) {
				char key[ 512 ];
				if ( ( shader.surfaceFlags & raven::SURF_SKY ) != 0 || !archiveView_t::Normalize( shader.name, key ) ) {
					common->Warning( "jkxQ3Convert: unsupported implicit sky or invalid material name '%s'",
									 shader.name );
					success = false;
					break;
				}
				implicitKeys[ i ] = key;
				keyStorage += uint64_t( implicitKeys[ i ].Allocated( ) );
				for ( int j = 0; j < i; ++j ) {
					if ( remainingWork == 0 ) {
						success = false;
						break;
					}
					--remainingWork;
					if ( implicitKeys[ j ] == implicitKeys[ i ] && surfaceKeys[ j ] == surfaceKeys[ i ] ) {
						names[ i ] = names[ j ];
						if ( trimWorldTriangles ) {
							opaqueOccluders[ i ] = opaqueOccluders[ j ];
						}
						nameStorage += uint64_t( names[ i ].Allocated( ) );
						break;
					}
				}
				if ( !success ) {
					common->Warning( "jkxQ3Convert: implicit material alias lookup exceeded work budget" );
					break;
				}
				if ( !names[ i ].IsEmpty( ) ) {
					continue;
				}
			}
			mapPortal_t portal;
			char		firstImage[ 512 ];
			const bool	portalShader	   = definition != NULL && IsPortalShader( file->view, definition->shader );
			const bool	missingPortalImage = portalShader && !( shader.surfaceFlags & raven::SURF_SKY ) &&
											 MissingPortalImage( assets, file->view, definition->shader, firstImage );
			const bool	boundWorldMirror   = portalShader && !missingPortalImage;
			if ( boundWorldMirror &&
				 ( modelIndex != 0 ||
				   !BindWorldMirror( portal, bsp, model, i,
									 baseHeld + exportTableBudget + assets.MemoryBytes( ) + library.MemoryBytes( ) +
										 PathMemory( owned ) + nameStorage + keyStorage,
									 remainingWork ) ) ) {
				common->Warning( "jkxQ3Convert: portal shader '%s' requires a coplanar world surface with one "
								 "source portal",
								 shader.name );
				success = false;
				break;
			}
			if ( definition != NULL && !boundWorldMirror && exported[ selected ] >= 0 &&
				 surfaceKeys[ exported[ selected ] ] == surfaceKeys[ i ] &&
				 vertexAlphaProof[ exported[ selected ] ] == vertexAlphaProof[ i ] &&
				 ( !brushWorld || vertexLighting[ exported[ selected ] ].Matches( vertexLighting[ i ] ) ) ) {
				names[ i ] = names[ exported[ selected ] ];
				terrainBlends[ i ] = terrainBlends[ exported[ selected ] ];
				if ( trimWorldTriangles ) {
					opaqueOccluders[ i ] = opaqueOccluders[ exported[ selected ] ];
				}
				nameStorage += uint64_t( names[ i ].Allocated( ) );
				continue;
			}
			const uint64_t		 selectedMemory =
				file != NULL ? file->view.MemoryBytes( ) + uint64_t( file->bytes.NumAllocated( ) ) : 0;
			const uint64_t		 other = baseHeld + exportTableBudget + PathMemory( owned ) + nameStorage + keyStorage +
										 library.MemoryBytes( ) - selectedMemory + terrainImages.Allocated( );
			const idStr			 materialStem = idStr( stem ) + va( "_m%d", i );
			success							  = ExportMaterial(
				assets, file != NULL ? file->view : implicitSource, file != NULL ? file->bytes : implicitBytes,
				definition != NULL ? definition->shader : -1, other, materialStem, names[ i ], owned, remainingWork,
				remainingOutput, remainingImageWork, definition == NULL ? shader.name : NULL, &shader, false,
				trimWorldTriangles ? &opaqueOccluders[ i ] : NULL, false,
				vertexAlphaProof[ i ] == SCENE_ALPHA_OPAQUE || vertexAlphaProof[ i ] == SCENE_RGBA_WHITE,
				boundWorldMirror, false, brushWorld && vertexAlphaProof[ i ] == SCENE_RGBA_WHITE, false, false,
				brushWorld ? &terrainBlends[ i ] : NULL,
				brushWorld && vertexLighting[ i ].count ? vertexLighting[ i ].rgb : NULL, portal.entity >= 0, NULL,
				brushWorld ? &terrainImages : NULL, missingPortalImage ? firstImage : NULL );
			if ( success && portal.entity >= 0 ) {
				for ( int portalIndex = 0; portalIndex < portals.Num( ); ++portalIndex ) {
					const mapPortal_t &otherPortal = portals[ portalIndex ];
					if ( otherPortal.entity == portal.entity ) {
						common->Warning( "jkxQ3Convert: more than one shader for remote portal %d", portal.entity );
						success = false;
						break;
					}
				}
				if ( !success ) {
					break;
				}
				portals.Append( portal );
			}
			if ( success ) {
				nameStorage += uint64_t( names[ i ].Allocated( ) );
				if ( selected >= 0 ) {
					exported[ selected ] = i;
				}
				++generated;
				common->Printf( "jkxQ3Convert: scene shader %d '%s' -> %s\n", i, shader.name, names[ i ].c_str( ) );
			} else {
				common->Warning( "jkxQ3Convert: scene shader %d '%s' could not be exported from '%s'", i, shader.name,
								 file != NULL ? file->source.name : shader.name );
			}
		}
		terrainImages.Clear( );
		if ( success && isArena ) {
			success =
				ExportArenaRemaps( bsp, stem, assets, library, names, remaps,
								   baseHeld + exportTableBudget + nameStorage + keyStorage + library.MemoryBytes( ),
								   remainingWork, remainingOutput, remainingImageWork, owned, generated );
			keyStorage += uint64_t( remaps.NumAllocated( ) ) * sizeof( mapRemap_t );
		}
		const outputNamespaceScope_t modelScope( remaps );
		if ( success && ( arena.saga || arena.siege ) ) {
			idList<icarusSoundEntry_t> sounds;
			success = BindObjectiveSounds( assets, stem, arena, sounds );
			campaign.sounds.Append( sounds );
			campaign.sounds.Append( campaign.siegeSounds );
		}
		for ( int i = 0; i < campaign.sounds.Num( ) && success; ++i ) {
			const icarusSoundEntry_t &sound = campaign.sounds[ i ];
			const uint64_t			  held	= assets.MemoryBytes( ) + library.MemoryBytes( ) + exportTableBudget +
											  PathMemory( owned ) + nameStorage + keyStorage;
			idStr sample;
			idStr shader;
			// Keep each authored playback policy, even when two cues use
			// the same sample. Default cues used to rely on implicit shaders.
			success =
				held < limits.memoryLimit &&
				BindRetailSound( assets, sound.reference, sample, owned, limits.memoryLimit - held, &remainingOutput,
								 &remainingWork ) &&
				ExportIcarusSoundShader( sound.path, sample, shader, remainingOutput, sound.music,
										 sound.mode == ICARUS_SOUND_GLOBAL, sound.looping,
										 sound.mode == ICARUS_SOUND_ARENA ||
											 ( sound.mode == ICARUS_SOUND_DEFAULT && !sound.music && !sound.looping ) );
			if ( success ) {
				owned.Append( shader );
			}
		}
		if ( success && brushWorld && refreshMap == NULL ) {
			success =
				ExportBakedModels( bsp, model, retailBase, assets,
								   baseHeld + exportTableBudget + nameStorage + keyStorage + library.MemoryBytes( ),
								   remainingWork, remainingOutput, owned, bakedEntities, names, stem, bakedSurfaces );
			if ( success && modelIndex == 0 ) {
				success = ExportSceneFlares(
					bsp, model, stem, assets, library,
					baseHeld + exportTableBudget + nameStorage + keyStorage + library.MemoryBytes( ), limits,
					remainingWork, remainingOutput, remainingImageWork, owned, bakedEntities );
			}
		}
		if ( success && emitRunners && sourceBsp != NULL ) {
			success = ExportJK2SceneCaptions( assets, sourceBsp, stem, campaign.sounds, owned );
		}
		if ( success && ( emitRunners || outputNamespace.academy ) && modelIndex == 0 && !refreshMap ) {
			success =
				ExportReplicators( bsp, retailBase, stem, assets, campaign,
								   baseHeld + exportTableBudget + nameStorage + keyStorage + library.MemoryBytes( ),
								   remainingWork, remainingOutput, owned ) &&
				ExportRackGoods( retailBase, stem, assets, campaign,
								 baseHeld + exportTableBudget + nameStorage + keyStorage + library.MemoryBytes( ),
								 remainingWork, remainingOutput, owned ) &&
				( !arena.longName.IsEmpty( ) ||
				  ExportPanelTurrets( bsp, retailBase, stem, assets,
									  baseHeld + exportTableBudget + nameStorage + keyStorage + library.MemoryBytes( ),
									  remainingWork, remainingOutput, owned ) );
		}
		if ( success && modelIndex == 0 && !refreshMap &&
			 ( emitRunners || outputNamespace.academy || !arena.longName.IsEmpty( ) || campaign.entries.Num( ) > 0 ||
			   campaignScene ) ) {
			success =
				ExportWeatherMedia( bsp, stem, !arena.longName.IsEmpty( ), assets, weatherMedia,
									baseHeld + exportTableBudget + nameStorage + keyStorage + library.MemoryBytes( ),
									remainingWork, remainingOutput, owned ) &&
				ExportMapEquipment( bsp, retailBase, stem, !arena.longName.IsEmpty( ), assets, volumeCues, campaign,
									baseHeld + exportTableBudget + nameStorage + keyStorage + library.MemoryBytes( ),
									remainingWork, remainingOutput, remainingImageWork, owned );
		} else if ( success && modelIndex == 0 && !refreshMap ) {
			// A worldspawn score does not depend on NPCs, equipment or runners.
			entityView_t entities;
			entitySettings_t musicLimits;
			musicLimits.limits.maximumReferences = remainingWork;
			success = entities.Open( bsp, musicLimits );
			if ( success ) {
				remainingWork -= entities.Diagnostic( ).references;
				success = ExportVolumeSounds( entities, assets, stem, false, volumeCues, campaign.entries,
											  remainingWork, remainingOutput, owned, true );
			}
		}
		if ( success && ( outputNamespace.academy || !arena.longName.IsEmpty( ) ) && modelIndex == 0 && !refreshMap ) {
			success =
				ExportPlacedModels( retailBase, stem, assets, campaign, library, isArena,
									baseHeld + exportTableBudget + nameStorage + keyStorage + library.MemoryBytes( ),
									remainingWork, remainingOutput, owned );
		}
		if ( success && ( emitRunners || outputNamespace.academy ) && modelIndex == 0 && !refreshMap ) {
			success = ExportLocalAmbience( bsp, assets, stem, isArena, campaign.ambienceEntities, remainingOutput,
										   remainingWork, owned );
		}
		if ( success && emitRunners ) {
			success =
				ExportPlacedModels( retailBase, stem, assets, campaign, library, isArena,
									baseHeld + exportTableBudget + nameStorage + keyStorage + library.MemoryBytes( ),
									remainingWork, remainingOutput, owned );
		}
		if ( success && isArena ) {
			FinishArenaRemaps( remaps );
		}
		if ( success && emitSurfaces ) {
			for ( int i = 0; i < shaderCount && success; ++i ) {
				if ( used[ i ] != 1 ) {
					continue;
				}
				bspShader_t shader;
				bsp.ReadShader( i, shader );
				const emissionMaskSettings_t *profile = FindEmissionMaskSettings( shader.name );
				surfaceEmission_t			 &emission = emissions[ i ];
				if ( profile == NULL ||
					 ( emission.intensity <= 0 && ( !supplementalGlow || profile->supplementalIntensity <= 0 ) ) ) {
					continue;
				}
				if ( emission.intensity <= 0 ) {
					emission.intensity		  = profile->supplementalIntensity;
					emission.supplementalGlow = true;
					emission.detail			  = profile->surfaceDetail;
				}
				if ( skipProvisionalRamps ) {
					continue;
				}
				surfaceMaskImage_t &mask = surfaceMasks.Alloc( );
				mask.shader				 = i;
				mask.stripFalloff		 = profile->stripFalloff;
				assetReference_t   reference;
				idList<byte>	   encoded;
				uint64_t		   peak = 0;
				materialSettings_t settings;
				settings.limits		= limits;
				const uint64_t held = assets.MemoryBytes( ) + baseHeld + PathMemory( owned ) + exportTableBudget +
									  nameStorage + keyStorage + library.MemoryBytes( ) + surfaceMaskBytes;
				success =
					held < limits.memoryLimit && assets.Image( profile->sourceImage, reference ) &&
					ReadSourcePixels( assets, reference, limits.memoryLimit - held, encoded, mask.pixels, mask.width,
									  mask.height, remainingWork, peak, remainingImageWork, settings );
				if ( success && held + encoded.NumAllocated( ) < limits.memoryLimit ) {
					settings.limits.memoryLimit -= size_t( held + encoded.NumAllocated( ) );
					idVec3 tint;
					success =
						GenerateEmissionMask( mask.pixels, mask.width, mask.height, *profile, settings.limits,
											  remainingImageWork, profile->usePeakChannel ? tint.ToFloatPtr( ) : NULL );
					if ( success && profile->usePeakChannel ) {
						const float peakColor = Max( emission.color.x, Max( emission.color.y, emission.color.z ) );
						emission.color		  = tint * peakColor;
					}
					surfaceMaskBytes += mask.pixels.NumAllocated( );
				} else {
					success = false;
				}
				if ( !success ) {
					common->Warning( "jkxQ3Convert: cannot load source emission mask for %s", shader.name );
				}
			}
		}
	}

	const int explicitSunCount = suns.Num( );
	for ( int index = 0; success && hasSkyEmission && index < model.surfaceCount; ++index ) {
		bspSurface_t surface;
		const int	 source = model.firstSurface + index;
		if ( remainingWork == 0 || !bsp.ReadSurface( source, surface ) ) {
			success = false;
			break;
		}
		--remainingWork;
		const surfaceEmission_t &emission = skyEmissions[ surface.shader ];
		if ( emission.intensity == 0 || surface.type == MST_FLARE ||
			 ( surface.type != MST_PATCH && surface.indexCount == 0 ) ) {
			continue;
		}
		bspShader_t shader;
		if ( !bsp.ReadShader( surface.shader, shader ) ) {
			success = false;
			break;
		}
		if ( ( shader.surfaceFlags & ( raven::SURF_SKY | raven::SURF_NODRAW ) ) != raven::SURF_SKY ) {
			continue;
		}
		geometrySettings_t geometry;
		const uint64_t	   held =
			baseHeld + PathMemory( owned ) + nameStorage + keyStorage + projectorAreas.StorageBytes( );
		if ( held >= geometry.limits.memoryLimit ) {
			success = false;
			break;
		}
		geometry.limits.memoryLimit -= size_t( held - uint64_t( bsp.FileBytes( ) ) );
		geometry.limits.maximumReferences = remainingWork;
		surfaceMesh_t		 mesh;
		geometryDiagnostic_t diagnostic;
		sunLight_t			 fill;
		if ( !DecodeSurface( bsp, source, geometry, mesh, diagnostic ) ) {
			common->Warning( "jkxQ3Convert: cannot decode emitting sky surface %d", source );
			success = false;
			break;
		}
		remainingWork -= diagnostic.referencesProcessed;
		if ( !BuildSkySurfaceFill( mesh, model, emission.intensity, emission.color.ToFloatPtr( ), geometry.limits,
								   remainingWork, fill ) ) {
			common->Warning( "jkxQ3Convert: cannot build sky fill from surface %d", source );
			success = false;
			break;
		}
		const int skyFillCount = suns.Num( ) - explicitSunCount;
		if ( uint64_t( skyFillCount ) > remainingWork ) {
			success = false;
			break;
		}
		remainingWork -= uint64_t( skyFillCount );
		bool duplicate = false;
		for ( int previous = explicitSunCount; previous < suns.Num( ); ++previous ) {
			if ( SameSkySurfaceFill( suns[ previous ], fill ) ) {
				duplicate = true;
				break;
			}
		}
		if ( duplicate ) {
			continue;
		}
		if ( skyFillCount >= MAX_SCENE_SKY_FILLS ) {
			common->Warning( "jkxQ3Convert: unique authored sky fill count exceeds %d", MAX_SCENE_SKY_FILLS );
			success = false;
			break;
		}
		suns.Append( fill );
	}
	skyEmissions.Clear( );
	if ( success && suns.Num( ) > explicitSunCount ) {
		common->Printf( "jkxQ3Convert: generated %d authored sky fills (in addition to %d suns)\n",
						suns.Num( ) - explicitSunCount, explicitSunCount );
	}
	const worldTriangleTrace_t *triangleTrace = NULL;
	uint64_t					staticModelBytes = 0;
	if ( success && trimWorldTriangles ) {
		geometrySettings_t geometry;
		const uint64_t	   held =
			baseHeld + PathMemory( owned ) + nameStorage + keyStorage + projectorAreas.StorageBytes( );
		if ( held >= geometry.limits.memoryLimit ) {
			success = false;
		} else {
			geometry.limits.memoryLimit -= size_t( held - uint64_t( bsp.FileBytes( ) ) );
			geometry.limits.maximumReferences = remainingWork;
			idList<staticOccluderTriangle_t> native;
			if ( staticOccluderMap != NULL ) {
				success = CollectNativeStaticOccluders( *staticOccluderMap, geometry.limits, remainingWork, native,
														staticModelBytes );
				const uint64_t nativeBytes =
					staticModelBytes + uint64_t( native.NumAllocated( ) ) * sizeof( staticOccluderTriangle_t );
				success = success && nativeBytes < geometry.limits.memoryLimit;
				if ( success ) {
					geometry.limits.memoryLimit -= size_t( nativeBytes );
					common->Printf( "jkxQ3Convert: collected %d opaque native static triangles\n", native.Num( ) );
				}
			}
			success = success && worldTriangles.Build( bsp, opaqueOccluders.Ptr( ), opaqueOccluders.Num( ), geometry,
													   remainingWork, staticOccluderMap != NULL ? &native : NULL );
		}
		if ( success ) {
			triangleTrace = &worldTriangles;
			const char *traceRole = spotTrim != NULL || projectorProc != NULL
										? ( pointTrim != NULL ? "point/projector" : "projector" )
										: "point";
			common->Printf( "jkxQ3Convert: %s occlusion indexed %d opaque world triangles (%llu bytes)\n", traceRole,
							worldTriangles.TriangleCount( ),
							static_cast<unsigned long long>( worldTriangles.MemoryBytes( ) ) );
		} else {
			common->Warning( "jkxQ3Convert: could not index world triangles within geometry, work or memory limits" );
		}
	}
	int						 boundSurfaceCount = 0;
	const mapScriptRunner_t *exitRamp		   = refreshRamp;
	if ( success && emitSurfaces && exitRamp == NULL ) {
		for ( int i = 0; i < campaign.entries.Num( ); ++i ) {
			const mapScriptRunner_t &entry = campaign.entries[ i ];
			if ( entry.sourceEntity == 296 && entry.usableModel == 125 && entry.scriptedMover &&
				 strcmp( entry.scriptTargetName, "exit_ramp" ) == 0 ) {
				exitRamp = &entry;
				break;
			}
		}
	}
	const int ownerCount = refreshMap != NULL ? int( exitRamp != NULL ) : campaign.entries.Num( );
	for ( int pass = 0; success && emitSurfaces && pass <= ownerCount; ++pass ) {
		const bool				 bound = pass != 0;
		const mapScriptRunner_t *owner =
			!bound ? NULL : ( refreshMap != NULL ? exitRamp : &campaign.entries[ pass - 1 ] );
		if ( bound && ( owner == NULL || !IsInlineSurfaceEmitter( *owner ) ) ) {
			continue;
		}
		const bool legacyRamp	= bound && owner == exitRamp;
		bspModel_t emitterModel = model;
		if ( bound &&
			 ( !bsp.ReadModel( owner->usableModel, emitterModel ) ||
			   ( legacyRamp && ( emitterModel.firstSurface != 13409 || emitterModel.surfaceCount != 18 ) ) ) ) {
			common->Warning( "jkxQ3Convert: unverified inline emitter owner %d", owner->sourceEntity );
			success = false;
			break;
		}
		for ( int i = 0; i < emitterModel.surfaceCount && success; ++i ) {
			bspSurface_t surface;
			if ( remainingWork == 0 || !bsp.ReadSurface( emitterModel.firstSurface + i, surface ) ) {
				success = false;
				break;
			}
			--remainingWork;
			const surfaceEmission_t &emission = emissions[ surface.shader ];
			if ( surface.type == MST_FLARE || used[ surface.shader ] != 1 || emission.intensity == 0 ||
				 ( bound && emission.supplementalGlow ) ) {
				continue;
			}
			bspShader_t emitterShader;
			if ( !bsp.ReadShader( surface.shader, emitterShader ) ) {
				success = false;
				break;
			}
			if ( ( emitterShader.surfaceFlags & raven::SURF_NODRAW ) != 0 ||
				 ( surface.type != MST_PATCH && surface.indexCount == 0 ) ) {
				continue;
			}
			const uint64_t held = baseHeld + PathMemory( owned ) + nameStorage + keyStorage +
								  projectorAreas.StorageBytes( ) + worldTriangles.MemoryBytes( ) + staticModelBytes +
								  surfaceMaskBytes;
			geometrySettings_t geometry;
			if ( held >= geometry.limits.memoryLimit || surfaceLights.Num( ) >= MAX_SURFACE_LIGHTS ) {
				common->Warning( "jkxQ3Convert: surface emitter memory or count limit exceeded" );
				success = false;
				break;
			}
			geometry.limits.memoryLimit -= size_t( held - uint64_t( bsp.FileBytes( ) ) );
			geometry.limits.maximumReferences = remainingWork;
			surfaceMesh_t		 mesh;
			geometryDiagnostic_t diagnostic;
			if ( !DecodeSurface( bsp, emitterModel.firstSurface + i, geometry, mesh, diagnostic ) ) {
				common->Warning( "jkxQ3Convert: cannot decode emitting surface %d", emitterModel.firstSurface + i );
				success = false;
				break;
			}
			remainingWork -= diagnostic.referencesProcessed;
			const uint64_t footprintWork = uint64_t( mesh.indices.Num( ) ) * 2;
			if ( footprintWork > remainingWork ) {
				success = false;
				break;
			}
			remainingWork -= footprintWork;
			mapSurfaceLight_t light;
			if ( !BuildSurfaceLight( mesh, emission, light ) ) {
				common->Warning( "jkxQ3Convert: cannot fit emitting surface %d", mesh.sourceSurface );
				success = false;
				break;
			}
			light.supplementalGlow				  = emission.supplementalGlow;
			light.surfaceDetail					  = emission.detail;
			const surfaceLightSettings_t &profile = FindSurfaceLightSettings( emitterShader.name );
			light.fixtureFlare		  = !bound && profile.flare.materialSuffix != NULL ? &profile.flare : NULL;
			const uint64_t indexCount = mesh.indices.Num( );
			const uint64_t footprintFitWork =
				mesh.source.type == MST_PLANAR && indexCount <= 96 ? indexCount * indexCount : 0;
			if ( footprintFitWork > remainingWork ) {
				common->Warning( "jkxQ3Convert: surface-light footprint fitting exceeds the work budget" );
				success = false;
				break;
			}
			remainingWork -= footprintFitWork;
			FitSurfaceLightFootprint( mesh, light );
			const bool			curved = NeedsCurvedProjection( mesh, light );
			surfaceMaskImage_t *mask   = NULL;
			for ( int j = 0; j < surfaceMasks.Num( ); ++j ) {
				if ( surfaceMasks[ j ].shader == surface.shader ) {
					mask = &surfaceMasks[ j ];
					break;
				}
			}
			idList<byte> curvedMask;
			if ( curved ) {
				if ( !FitCurvedSurfaceProjector( mesh, geometry.patchSubdivisions, light ) ||
					 ( !skipProvisionalRamps && !RasterizeCurvedSurfaceMask( mesh, light, mask, geometry.limits,
																			 remainingImageWork, curvedMask ) ) ) {
					common->Warning( "jkxQ3Convert: curved emission projection failed for surface %d",
									 mesh.sourceSurface );
					success = false;
					break;
				}
				++curvedSurfaceCount;
				if ( mask != NULL ) {
					++mask->projectors;
				}
			}
			if ( light.fixtureFlare != NULL ) {
				if ( !FindFixtureRecess( bsp, emitterModel, mesh, geometry.limits, remainingWork, light ) ) {
					common->Warning( "jkxQ3Convert: housing detection failed for surface %d", mesh.sourceSurface );
					success = false;
					break;
				}
			}
			// Trace from the exposed aperture so a recessed fixture cannot
			// mistake its own lip for the far receiver.
			if ( !ClearSurfaceLightHousing( light ) ) {
				common->Warning( "jkxQ3Convert: invalid source housing clearance for surface %d", mesh.sourceSurface );
				success = false;
				break;
			}
			if ( bound ) {
				if ( ( legacyRamp && ( ( mesh.sourceSurface != 13414 && mesh.sourceSurface != 13420 ) ||
									   strcmp( emitterShader.name, "textures/impdetention/light_white" ) != 0 ) ) ||
					 !PlaceBoundSurfaceLight( light, owner->sourceEntity, owner->origin ) ) {
					common->Warning( "jkxQ3Convert: unverified bound surface emitter %d on owner %d",
									 mesh.sourceSurface, owner->sourceEntity );
					success = false;
					break;
				}
				light.scopedToOwner = !legacyRamp;
				if ( legacyRamp ) {
					++boundSurfaceCount;
				}
			}
			projectorTrim_t trim;
			if ( !bound && spotTrim != NULL ) {
				lightRaySettings_t sampling = *spotTrim;
				if ( light.supplementalGlow ) {
					// Long tiled strips still use the same depth fitter. Bound their initial
					// sampling grid so its adaptive second pass can refine within the ray budget.
					const lightProjector_t &spot = light.projector;
					const idVec3			right( spot.right[ 0 ], spot.right[ 1 ], spot.right[ 2 ] );
					const idVec3			up( spot.up[ 0 ], spot.up[ 1 ], spot.up[ 2 ] );
					const double			expansion =
						Max( double( spot.nearDepth ), light.apexOffset + sampling.referenceDepth ) / spot.targetDepth;
					sampling.spacing =
						Max( sampling.spacing, 2.0 * Max( right.Length( ), up.Length( ) ) * expansion / 64.0 );
				}
				if ( !TrimProjectorDepth( bsp, model, sampling, geometry.limits, remainingWork, light.projector, trim,
										  triangleTrace, mesh.sourceSurface, light.apexOffset, curved ) ) {
					common->Warning( "jkxQ3Convert: surface trim trace failed for surface %d (%s, %llu work remaining)",
									 mesh.sourceSurface, emitterShader.name,
									 static_cast<unsigned long long>( remainingWork ) );
					success = false;
					break;
				}
			}
			if ( !curved && !bound && projectorProc != NULL ) {
				lightProjector_t fitted = light.projector;
				bool trimmed;
				if ( !FitProjectorAreaSides( projectorAreas, geometry.limits, remainingWork, fitted, trimmed, &bsp,
											 &model, triangleTrace, mesh.sourceSurface, trim.trimmed ) ) {
					common->Warning( "jkxQ3Convert: native area side fitting failed for surface %d",
									 mesh.sourceSurface );
					success = false;
					break;
				}
				if ( trimmed && FindEmissionMaskSettings( emitterShader.name ) != NULL ) {
					const uint64_t apertureWork = 2 * uint64_t( mesh.vertices.Num( ) );
					if ( apertureWork > remainingWork ) {
						common->Warning( "jkxQ3Convert: surface aperture check exceeds the work budget" );
						success = false;
						break;
					}
					remainingWork -= apertureWork;
					trimmed = PreservesSurfaceAperture( mesh, light.projector, fitted );
				}
				if ( trimmed ) {
					light.projector = fitted;
					++areaTrimmedSurfaces;
				}
			}
			// Apply the spread after the geometric trim so the fitted cap depths
			// and fixture opening match the original projection.
			if ( !curved && !WidenSurfaceLightProjector( light, profile.projectorSpreadDegrees ) ) {
				common->Warning( "jkxQ3Convert: invalid projector spread for surface %d", mesh.sourceSurface );
				success = false;
				break;
			}
			if ( !ClearSurfaceLightHousing( light ) ) {
				common->Warning( "jkxQ3Convert: housing clearance exceeds projector for surface %d",
								 mesh.sourceSurface );
				success = false;
				break;
			}
			float offset   = profile.sourceOffset;
			bool  wallWash = false;
			for ( int j = 0; j < surfaceOffsets.Num( ); ++j ) {
				surfaceOffsetOverride_t &override = surfaceOffsets[ j ];
				if ( override.surface == mesh.sourceSurface ) {
					offset			 = override.distance;
					wallWash		 = override.wallWash;
					override.applied = true;
					break;
				}
			}
			float padding = 0;
			if ( offset > 0 ) {
				float aim[ 3 ] = { };
				if ( wallWash && profile.wallAimSlope > 0 && !bound &&
					 !AimSurfaceLightAtAdjacentWall( light, profile, bsp, model, triangleTrace, geometry.limits,
													 remainingWork, aim, padding ) ) {
					success = false;
					break;
				}
				if ( padding > 0 ) {
					RestoreWallWashAperture( light );
				}
				float	   applied = offset;
				const bool fitted  = !bound && projectorProc != NULL
										 ? FitSurfaceLightSourceOffset( light, offset, aim, padding, projectorAreas,
																		geometry.limits, remainingWork, applied )
										 : SetSurfaceLightSourceOffset( light, offset, aim, padding );
				if ( !fitted ) {
					common->Warning( "jkxQ3Convert: invalid source offset for surface %d", mesh.sourceSurface );
					success = false;
					break;
				}
				if ( applied < offset ) {
					++areaLimitedSetbacks;
					common->Printf( "jkxQ3Convert: surface %d source offset limited from %.1f to %.1f units\n",
									mesh.sourceSurface, double( offset ), double( applied ) );
				}
				if ( applied == 0 ) {
					padding = 0;
				}
				if ( padding > 0 ) {
					for ( int axis = 0; axis < 3; ++axis ) {
						light.color[ axis ] *= profile.wallBrightnessScale;
					}
				}
				++setbackSurfaceCount;
				wallAimedSurfaceCount += padding > 0;
			}
			int	  fadeAxis		   = -1;
			float maskUV[ 2 ][ 3 ] = { };
			bool  rasterized	   = curved;
			if ( !curved && mask != NULL ) {
				if ( !SurfaceMaskUV( mesh, light, maskUV ) ) {
					// Academy can batch coplanar strips with different texture
					// axes into one draw surface. Sample each indexed triangle
					// in its own UV basis on the final projector plane.
					if ( outputNamespace.academy && mesh.source.type == MST_PLANAR ) {
						if ( !skipProvisionalRamps && !RasterizeCurvedSurfaceMask( mesh, light, mask, geometry.limits,
																				   remainingImageWork, curvedMask ) ) {
							common->Warning( "jkxQ3Convert: cannot rasterize planar emitter %d", mesh.sourceSurface );
							success = false;
							break;
						}
						rasterized = true;
						++mask->nonAffineFaces;
					} else {
						// A single projector cannot reproduce non-affine source UVs.
						// Keep the authored visual glow on these supplemental fixtures.
						if ( emission.supplementalGlow ) {
							++mask->nonAffineFaces;
							continue;
						}
						common->Warning( "jkxQ3Convert: no planar emission mask UVs for surface %d (%s)",
										 mesh.sourceSurface, emitterShader.name );
						success = false;
						break;
					}
				}
				if ( !rasterized && padding > 0 ) {
					// A wall-wash reaches outside the housing across the row.
					// Preserve its long-axis repeats and extend the central strip
					// across the padded width, without repeating the short axis.
					const idVec3 right( light.flareRight[ 0 ], light.flareRight[ 1 ], light.flareRight[ 2 ] );
					const idVec3 up( light.flareUp[ 0 ], light.flareUp[ 1 ], light.flareUp[ 2 ] );
					fadeAxis				  = right.LengthSqr( ) < up.LengthSqr( ) ? 0 : 1;
					const float stripPosition = ChooseSurfaceMaskStrip( *mask, maskUV, fadeAxis );
					for ( int axis = 0; axis < 2; ++axis ) {
						maskUV[ axis ][ 2 ] += stripPosition * maskUV[ axis ][ fadeAxis ];
						maskUV[ axis ][ fadeAxis ] = 0;
					}
				}
				++mask->projectors;
				++maskedSurfaceCount;
			}
			const surfaceRectangleMask_t *rectangle = NULL;
			if ( !curved && !skipProvisionalRamps &&
				 ( idStr::Icmp( emitterShader.name, "textures/kejim/flatwhite" ) == 0 ||
				   idStr::Icmp( emitterShader.name, "textures/kejim/flatwhite_half" ) == 0 ||
				   idStr::Icmp( emitterShader.name, "textures/kejim/flatblue" ) == 0 ) ) {
				rectangle = FindSurfaceRectangleMask( light, rectangleMasks, geometry.limits, remainingImageWork );
				if ( rectangle == NULL ) {
					common->Warning( "jkxQ3Convert: invalid rectangle mask for surface %d", mesh.sourceSurface );
					success = false;
					break;
				}
				++rectangleLightCount;
			}
			if ( !skipProvisionalRamps && !ExportSurfaceRamps( stem, light, geometry.limits, owned, remainingOutput,
															   remainingImageWork, rasterized ? NULL : mask, maskUV,
															   fadeAxis, rectangle, rasterized ? &curvedMask : NULL ) ) {
				common->Warning( "jkxQ3Convert: surface attenuation output failed for surface %d", mesh.sourceSurface );
				success = false;
				break;
			}
			surfaceLights.Append( light );
		}
	}
	if ( success && exitRamp != NULL && boundSurfaceCount != 2 ) {
		common->Warning( "jkxQ3Convert: expected two bound Kejim exit ramp projectors, got %d", boundSurfaceCount );
		success = false;
	}
	for ( int i = 0; success && i < surfaceOffsets.Num( ); ++i ) {
		if ( !surfaceOffsets[ i ].applied ) {
			common->Warning( "jkxQ3Convert: surface offset refers to non-emitting surface %d",
							 surfaceOffsets[ i ].surface );
			success = false;
		}
	}
	if ( success && emitSurfaces ) {
		common->Printf( "jkxQ3Convert: set source offset on %d surface lights (%d aimed toward adjacent walls)\n",
						setbackSurfaceCount, wallAimedSurfaceCount );
	}
	if ( success && areaLimitedSetbacks > 0 ) {
		common->Printf( "jkxQ3Convert: area-limited source offsets on %d surface lights\n", areaLimitedSetbacks );
	}
	if ( success && rectangleLightCount > 0 ) {
		common->Printf( "jkxQ3Convert: %d flat-panel surface lights used %d rectangular masks\n", rectangleLightCount,
						rectangleMasks.Num( ) );
	}
	if ( success && curvedSurfaceCount > 0 ) {
		common->Printf( "jkxQ3Convert: exported %d curved surface light masks\n", curvedSurfaceCount );
	}
	if ( success && maskedSurfaceCount > 0 ) {
		common->Printf( "jkxQ3Convert: aligned emission masks to source UVs on %d surface lights\n",
						maskedSurfaceCount );
	}
	for ( int i = 0; success && i < surfaceMasks.Num( ); ++i ) {
		const surfaceMaskImage_t &mask = surfaceMasks[ i ];
		bspShader_t				  shader;
		bsp.ReadShader( mask.shader, shader );
		common->Printf( "jkxQ3Convert: %s emission mask on %d projectors%s\n", shader.name, mask.projectors,
						emissions[ mask.shader ].supplementalGlow ? " (supplemental)" : "" );
		if ( mask.nonAffineFaces > 0 ) {
			common->Printf( "jkxQ3Convert: %s retained visual glow on %d faces without affine UVs\n", shader.name,
							mask.nonAffineFaces );
		}
	}
	surfaceMasks.Clear( );
	emissions.Clear( );
	if ( refreshMap != NULL ) {
		const uint64_t held		   = uint64_t( bsp.FileBytes( ) ) + PathMemory( owned ) + staticMapBytes +
									 uint64_t( surfaceLights.NumAllocated( ) ) * sizeof( mapSurfaceLight_t );
		const size_t   memoryLimit = bspSettings_t( ).memoryLimit;
		if ( !success || held >= memoryLimit ||
			 !PublishSurfaceRefresh( stem, refreshInputBase, *refreshMap, surfaceLights, exitRamp, allowKejimRamp,
									 owned, memoryLimit - size_t( held ) ) ) {
			for ( int i = 0; i < owned.Num( ); ++i ) {
				fileSystem->RemoveFileChecked( owned[ i ] );
			}
			common->Warning(
				"jkxQ3Convert: surface-refresh failed; generated dependencies from this invocation removed" );
		} else if ( projectorProc != NULL ) {
			common->Printf( "jkxQ3Convert: native areas trimmed %d surface-light volumes\n", areaTrimmedSurfaces );
		}
		return;
	}
	if ( success ) {
		for ( int i = 0; i < shaderCount; ++i ) {
			bindings[ i ] = names[ i ].IsEmpty( ) ? NULL : names[ i ].c_str( );
		}
		for ( int portalIndex = 0; portalIndex < portals.Num( ); ++portalIndex ) {
			const mapPortal_t &portal = portals[ portalIndex ];
			const uint64_t held = tableBudget + PathMemory( owned ) + nameStorage + keyStorage + RUNNER_SCRATCH_BYTES +
								  staticMapBytes + staticModelBytes + worldTriangles.MemoryBytes( ) +
								  portals.Allocated( );
			if ( !ExportPortalModel( bsp, stem, portal, bindings, held, remainingWork, remainingOutput, owned ) ) {
				common->Warning( "jkxQ3Convert: cannot export portal %d", portal.entity );
				success = false;
				break;
			}
			// Retain the source hull. Only the remote entity should draw this plane.
			bindings[ portal.shader ] = "textures/common/caulk";
		}
		idList<int> exportedUsables;
		for ( int i = 0; i < campaign.entries.Num( ) && success; ++i ) {
			const int usableModel = campaign.entries[ i ].usableModel;
			if ( brushWorld || usableModel == 0 || campaign.entries[ i ].placedModel[ 0 ] != '\0' ||
				 exportedUsables.FindIndex( usableModel ) >= 0 ) {
				continue;
			}
			if ( campaign.entries[ i ].collisionOnlyMover || campaign.entries[ i ].externalBrushClip ) {
				const idStr name	  = outputNamespace.Assets( "models" ) + stem + va( "_clip_b%d.lwo", usableModel );
				idStr		collision = name;
				collision.SetFileExtension( "cm" );
				idFile_Memory brush;
				mapSettings_t brushSettings;
				mapReport_t	  brushReport;
				if ( fileSystem->ReadFile( collision, NULL ) >= 0 ||
					 !WriteBrushCollisionEntity( bsp, usableModel, brush, brushSettings, brushReport ) ) {
					success = false;
					break;
				}
				Lexer lexer( LEXFL_NOFATALERRORS );
				lexer.LoadMemory( brush.GetDataPtr( ), brush.Length( ), name.c_str( ) );
				idMapEntity *entity = idMapEntity::Parse( lexer, false, CURRENT_MAP_VERSION, false );
				success =
					entity != NULL && collisionModelManager->WriteCollisionModelForMapEntity( entity, name, false );
				delete entity;
				if ( success ) {
					owned.Append( collision );
				}
				if ( !success || campaign.entries[ i ].collisionOnlyMover ) {
					exportedUsables.Append( usableModel );
					continue;
				}
			}
			const idStr output	= outputNamespace.Assets( "models" ) + stem + va( "_b%d.lwo", usableModel );
			const idStr pending = output + ".pending";
			if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( pending, NULL ) >= 0 ) {
				common->Warning( "jkxQ3Convert: usable model output already exists: %s", output.c_str( ) );
				success = false;
				break;
			}
			lwoSettings_t  modelSettings;
			const uint64_t modelHeld = tableBudget + PathMemory( owned ) + nameStorage + keyStorage +
									   RUNNER_SCRATCH_BYTES + staticMapBytes + staticModelBytes +
									   worldTriangles.MemoryBytes( );
			if ( modelHeld >= modelSettings.geometry.limits.memoryLimit ) {
				success = false;
				break;
			}
			modelSettings.geometry.limits.memoryLimit -= size_t( modelHeld );
			modelSettings.geometry.limits.maximumReferences = remainingWork;
			modelSettings.materialNames						= bindings.Ptr( );
			modelSettings.materialNameCount					= shaderCount;
			if ( campaign.entries[ i ].consoleSymbolOverlay ) {
				modelSettings.requiredShaderNamePart = "_puzzle0";
			}
			modelSettings.outputLimit						= remainingOutput;
			lwoReport_t report;
			{
				idFileLocal file( fileSystem->OpenFileWrite( pending ) );
				success = static_cast<idFile *>( file ) != NULL &&
						  WriteLwoModel( bsp, usableModel, *static_cast<idFile *>( file ), modelSettings, report ) &&
						  file->Sync( );
			}
			if ( !success || !fileSystem->PromoteFile( pending, output ) ) {
				fileSystem->RemoveFileChecked( pending );
				common->Warning( "jkxQ3Convert: usable model export failed for BSP model %d (%d)", usableModel,
								 int( report.error ) );
				success = false;
				break;
			}
			remainingWork -= report.references;
			remainingOutput -= report.bytesWritten;
			owned.Append( output );
			exportedUsables.Append( usableModel );
		}
	}
	if ( success && waypoints.Length( ) ) {
		success = PublishSceneGraph( outputNamespace.Map( stem ) + ".waypoints", waypoints, remainingOutput, owned );
	}
	if ( success && campaignScene && !isArena && original.RecordCount( LUMP_LIGHT_GRID ) > 0 &&
		 original.RecordCount( LUMP_LIGHT_ARRAY ) > 0 ) {
		idFile_Memory sight;
		success = BuildSightGrid( original, limits, stem, sight ) &&
				  PublishSceneGraph( outputNamespace.Map( stem ) + ".sightgrid", sight, remainingOutput, owned );
		if ( !success ) {
			common->Warning( "jkxQ3Convert: failed to export campaign sight grid for %s", stem );
		}
	}
	if ( success && isArena ) {
		success = ( variant != submap::DEFAULT_WORLD || PublishMultiplayerArena( arena, stem, owned ) ) &&
				  ExportArenaItems( bsp, retailBase, stem, bakedEntities, owned );
		bakedEntities += arena.entities;
	} else if ( success && !loadingKeys.IsEmpty( ) ) {
		success = PublishCampaignLoading( stem, loadingKeys, owned );
	}
	if ( success ) {
		const uint64_t held = tableBudget + PathMemory( owned ) + nameStorage + keyStorage +
							  uint64_t( waypoints.Length( ) ) + uint64_t( fogs.NumAllocated( ) ) * sizeof( mapFog_t ) +
							  uint64_t( suns.NumAllocated( ) ) * sizeof( sunLight_t ) +
							  uint64_t( surfaceLights.NumAllocated( ) ) * sizeof( mapSurfaceLight_t ) + 262144 +
							  ( emitRunners ? RUNNER_SCRATCH_BYTES : 0 ) + projectorAreas.StorageBytes( ) +
							  worldTriangles.MemoryBytes( ) + staticMapBytes + staticModelBytes;
		if ( uint64_t( owned.Num( ) ) > remainingWork ) {
			success = false;
		} else {
			remainingWork -= uint64_t( owned.Num( ) );
			success = ExportMap(
				bsp, bytes, modelIndex, stem, true, bindings.Ptr( ), bindings.Num( ), held, remainingWork,
				remainingOutput, fogs.Ptr( ), fogs.Num( ), suns.Ptr( ), suns.Num( ), pointTrim, spotTrim,
				surfaceLights.Ptr( ), surfaceLights.Num( ), groupPoints,
				( campaignScene || emitRunners || outputNamespace.academy || campaign.entries.Num( ) > 0 ) ? &campaign
																										   : NULL,
				projectorProc != NULL ? &projectorAreas : NULL, projectorMapCRC, inlineWorld, bakeOnlyPoints,
				triangleTrace, skipProvisionalRamps, brushWorld, &bakedEntities, isArena ? &arena : NULL,
				terrainBlends.Ptr( ), hasSceneSky, &bakedSurfaces, &volumeCues, &portals, &remaps, weatherMedia, &owned,
				&sceneRules );
		}
	}
	if ( !success ) {
		for ( int i = 0; i < owned.Num( ); ++i ) {
			fileSystem->RemoveFileChecked( owned[ i ] );
		}
		common->Warning( "jkxQ3Convert: lit scene failed; generated dependencies from this invocation removed" );
		return;
	}
	if ( projectorProc != NULL ) {
		common->Printf( "jkxQ3Convert: native areas trimmed %d surface-light volumes\n", areaTrimmedSurfaces );
	}
	common->Printf(
		"jkxQ3Convert: lit scene bound %d native materials; visibility, lighting quality and campaign remain "
		"unqualified\n",
		generated );
	if ( emitSurfaces ) {
		if ( skipProvisionalRamps ) {
			common->Printf( "jkxQ3Convert: skipped %d provisional surface ramp files; run surface-refresh before use\n",
							2 * surfaceLights.Num( ) );
		}
		common->Printf( "jkxQ3Convert: emitted %d world surface projectors\n",
						surfaceLights.Num( ) - boundSurfaceCount );
		if ( boundSurfaceCount != 0 ) {
			common->Printf( "jkxQ3Convert: emitted %d mover-bound surface projectors\n", boundSurfaceCount );
		}
	}
	if ( siblings ) {
		*siblings = selection.variants;
	}
}
