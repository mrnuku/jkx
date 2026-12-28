// Copyright (C) 2026 JKX
static bool RefreshFileSlotAvailable( const idStr &path ) {
	return fileSystem->ReadFile( path, NULL ) < 0 && fileSystem->ReadFile( path + ".pending", NULL ) < 0;
}

static bool CopyRefreshFile( const idStr &inputPath, const idStr &output, int sizeLimit, bool required,
							 idList<idStr> &owned ) {
	if ( !RefreshFileSlotAvailable( output ) ) {
		return false;
	}
	idFileLocal input( fileSystem->OpenFileRead( inputPath, false ) );
	if ( static_cast<idFile *>( input ) == NULL ) {
		return !required;
	}
	const int size = input->Length( );
	if ( size <= 0 || size > sizeLimit ) {
		return false;
	}
	const idStr pending = output + ".pending";
	bool		success;
	{
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		success = static_cast<idFile *>( file ) != NULL;
		char buffer[ 16384 ];
		for ( int offset = 0; success && offset < size; ) {
			const int count = Min( size - offset, int( sizeof( buffer ) ) );
			success			= input->Read( buffer, count ) == count && file->Write( buffer, count ) == count;
			offset += count;
		}
		success = success && file->Sync( );
	}
	if ( !success || !fileSystem->PromoteFile( pending, output ) ) {
		fileSystem->RemoveFileChecked( pending );
		return false;
	}
	owned.Append( output );
	return true;
}

static bool RefreshCompanionSlotsAvailable( const idStr &outputBase ) {
	return RefreshFileSlotAvailable( outputBase + ".script" ) &&
		   RefreshFileSlotAvailable( outputBase + ".entities.json" );
}

static bool CopyRefreshCompanions( const idStr &inputBase, const idStr &outputBase, idList<idStr> &owned ) {
	return CopyRefreshFile( inputBase + ".script", outputBase + ".script", RUNNER_SCRIPT_LIMIT, false, owned ) &&
		   CopyRefreshFile( inputBase + ".entities.json", outputBase + ".entities.json", 64 * 1024 * 1024, true,
							owned );
}

static bool ValidateSurfaceRampMaterial( const char *name, bool allowProvisional ) {
	char normalized[ 512 ];
	if ( !archiveView_t::Normalize( name, normalized ) || strcmp( name, normalized ) != 0 ) {
		return false;
	}
	const idMaterial *material = declManager->FindMaterial( name, false );
	if ( material == NULL || material->TestMaterialFlag( MF_DEFAULTED ) ) {
		return false;
	}
	if ( allowProvisional && strcmp( material->GetDescription( ), PROVISIONAL_SURFACE_RAMP_DESCRIPTION ) == 0 ) {
		const idImage *falloff	  = material->LightFalloffImage( );
		const idImage *projection = material->GetNumStages( ) == 1 ? material->GetStage( 0 )->texture.image : NULL;
		return falloff != NULL && strcmp( falloff->GetName( ), "_white" ) == 0 && projection != NULL &&
			   strcmp( projection->GetName( ), "_white" ) == 0;
	}
	const idStr path = name;
	return fileSystem->ReadFile( path + "_xy.tga", NULL ) > 0 && fileSystem->ReadFile( path + "_z.tga", NULL ) > 0;
}

static bool ValidateRampMaterial( const char *name ) {
	return ValidateSurfaceRampMaterial( name, false );
}

static bool ValidateReplacedRampMaterial( const char *name ) {
	return ValidateSurfaceRampMaterial( name, true );
}

static bool PublishSurfaceRefresh( const char *stem, const idStr &inputBase, const idList<char> &original,
								   const idList<mapSurfaceLight_t> &lights, const mapScriptRunner_t *exitRamp,
								   bool allowKejimRamp, idList<idStr> &owned, size_t memoryLimit ) {
	const idStr	  prefix = outputNamespace.Assets( "lights" ) + outputNamespace.LightStem( stem );
	mapSettings_t settings;
	settings.geometry.limits.memoryLimit = memoryLimit;
	settings.surfaceLights				 = lights.Ptr( );
	settings.surfaceLightCount			 = lights.Num( );
	settings.surfaceLightPrefix			 = prefix.c_str( );
	settings.scriptRunners				 = exitRamp;
	settings.scriptRunnerCount			 = exitRamp != NULL ? 1 : 0;
	mapReport_t	  report;
	idFile_Memory entities;
	if ( !WriteSurfaceMapLights( entities, settings, report ) ) {
		return false;
	}
	const idStr outputBase		= outputNamespace.Map( stem );
	const idStr map				= outputBase + ".map";
	const idStr material		= outputNamespace.Assets( "materials" ) + stem + "_surface_lights.mtr";
	const idStr pendingMap		= map + ".pending";
	const idStr pendingMaterial = material + ".pending";
	// Preserved movers still require their real ramps. Replaced movers only
	// need evidence of the declared topology-pass material.
	bool ( *validateRamp )( const char * ) =
		exitRamp != NULL ? ValidateReplacedRampMaterial : ( allowKejimRamp ? ValidateRampMaterial : NULL );
	bool		success;
	{
		idFileLocal file( fileSystem->OpenFileWrite( pendingMap ) );
		success = static_cast<idFile *>( file ) != NULL &&
				  SpliceSurfaceMapLights( original.Ptr( ), original.Num( ), entities.GetDataPtr( ), entities.Length( ),
										  *file, settings, validateRamp, report ) &&
				  file->Sync( );
	}
	const int refreshed = report.surfaceLightsRefreshed;
	if ( success ) {
		idFileLocal file( fileSystem->OpenFileWrite( pendingMaterial ) );
		success = static_cast<idFile *>( file ) != NULL && WriteSurfaceLightMaterials( *file, settings, report ) &&
				  file->Sync( );
	}
	if ( success && fileSystem->PromoteFile( pendingMaterial, material ) ) {
		owned.Append( material );
		if ( CopyRefreshCompanions( inputBase, outputBase, owned ) && fileSystem->PromoteFile( pendingMap, map ) ) {
			if ( exitRamp != NULL ) {
				common->Printf(
					"jkxQ3Convert: refreshed %d surface lights and attenuation ramps (2 mover-bound) in %s\n",
					refreshed, map.c_str( ) );
			} else {
				common->Printf( "jkxQ3Convert: refreshed %d world surface lights and attenuation ramps in %s\n",
								refreshed, map.c_str( ) );
			}
			return true;
		}
	}
	fileSystem->RemoveFileChecked( pendingMap );
	fileSystem->RemoveFileChecked( pendingMaterial );
	common->Warning( "jkxQ3Convert: surface-refresh rejected the map or could not publish outputs (%d)",
					 int( report.error ) );
	return false;
}

static bool CollectNativeStaticOccluders( const idMapFile &map, const bspSettings_t &limits, uint64_t &work,
										  idList<staticOccluderTriangle_t> &triangles, uint64_t &modelBytes ) {
	const idStr modelPrefix = outputNamespace.Assets( "models" );
	if ( gameEdit == NULL || renderModelManager == NULL || sessLocal.IsMapSpawned( ) ) {
		return false;
	}

	struct loadedOccluder_t {
		const char	  *path;
		idRenderModel *model;
	};

	idList<loadedOccluder_t> loaded;
	for ( int i = 1; i < map.GetNumEntities( ); ++i ) {
		if ( work == 0 || ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) ) {
			return false;
		}
		--work;
		const idMapEntity *entity = map.GetEntity( i );
		const idDict	  &args	  = entity->epairs;
		const char		  *name	  = args.GetString( "name" );
		const char		  *path	  = args.GetString( "model" );
		if ( entity->GetNumPrimitives( ) != 0 || idStr::Icmp( args.GetString( "classname" ), "func_static" ) != 0 ||
			 idStr::Icmp( name, "q3_source_world" ) == 0 || idStr::Icmp( name, path ) == 0 ||
			 !idStr::CheckExtension( path, ".lwo" ) ||
			 idStr::Cmpn( path, modelPrefix.c_str( ), modelPrefix.Length( ) ) != 0 || args.GetBool( "inline" ) ||
			 args.GetBool( "hide" ) || args.GetBool( "start_off" ) || args.GetBool( "noshadows" ) ||
			 args.GetBool( "solid", "1" ) == false || args.FindKey( "bind" ) != NULL ||
			 args.FindKey( "skin" ) != NULL || args.FindKey( "shader" ) != NULL ||
			 args.FindKey( "script_init" ) != NULL || args.MatchPrefix( "target" ) != NULL ||
			 args.GetString( "source_targetname" )[ 0 ] != '\0' ||
			 args.GetString( "source_script_targetname" )[ 0 ] != '\0' ) {
			continue;
		}
		idRenderModel *model = NULL;
		for ( int j = 0; j < loaded.Num( ); ++j ) {
			if ( work == 0 ) {
				return false;
			}
			--work;
			if ( idStr::Cmp( path, loaded[ j ].path ) == 0 ) {
				model = loaded[ j ].model;
				break;
			}
		}
		if ( model == NULL ) {
			const uint64_t triangleBytes = uint64_t( triangles.NumAllocated( ) ) * sizeof( staticOccluderTriangle_t );
			const int	   size			 = fileSystem->ReadFile( path, NULL );
			if ( size <= 0 || size > 16 * 1024 * 1024 ||
				 uint64_t( size ) + modelBytes + triangleBytes > limits.memoryLimit ) {
				return false;
			}
			model = renderModelManager->CheckModel( path );
			if ( model == NULL || model->IsDefaultModel( ) || model->IsDynamicModel( ) != DM_STATIC ) {
				return false;
			}
			const int previousCapacity = loaded.NumAllocated( );
			if ( loaded.Num( ) == previousCapacity ) {
				const int capacity = Max( 16, previousCapacity * 2 );
				if ( modelBytes + triangleBytes + uint64_t( model->Memory( ) ) +
						 uint64_t( capacity ) * sizeof( loadedOccluder_t ) >
					 limits.memoryLimit ) {
					return false;
				}
				loaded.Resize( capacity );
				modelBytes += uint64_t( capacity - previousCapacity ) * sizeof( loadedOccluder_t );
			}
			modelBytes += uint64_t( model->Memory( ) );
			if ( modelBytes + triangleBytes > limits.memoryLimit ) {
				return false;
			}
			loaded.Append( { path, model } );
		}
		renderEntity_t placement = { };
		gameEdit->ParseSpawnArgsToRenderEntity( &args, &placement );
		for ( int j = 0; j < model->NumSurfaces( ); ++j ) {
			const modelSurface_t *surface = model->Surface( j );
			if ( surface == NULL || surface->shader == NULL || surface->geometry == NULL ||
				 surface->shader->TestMaterialFlag( MF_DEFAULTED ) || !surface->shader->IsDrawn( ) ||
				 surface->shader->Coverage( ) != MC_OPAQUE || surface->shader->Deform( ) != DFRM_NONE ||
				 !surface->shader->SurfaceCastsShadow( ) ) {
				continue;
			}
			const srfTriangles_t &mesh = *surface->geometry;
			if ( mesh.numIndexes < 0 || mesh.numIndexes % 3 != 0 || mesh.indexes == NULL || mesh.verts == NULL ||
				 uint64_t( mesh.numIndexes ) > work ) {
				return false;
			}
			work -= mesh.numIndexes;
			for ( int base = 0; base < mesh.numIndexes; base += 3 ) {
				if ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
					return false;
				}
				if ( triangles.Num( ) >= 1000000 ) {
					return false;
				}
				if ( triangles.Num( ) == triangles.NumAllocated( ) ) {
					const int capacity = Min( 1000000, Max( 256, triangles.Num( ) * 2 ) );
					if ( modelBytes +
							 uint64_t( capacity + triangles.NumAllocated( ) ) * sizeof( staticOccluderTriangle_t ) >
						 limits.memoryLimit ) {
						return false;
					}
					triangles.Resize( capacity );
				}
				staticOccluderTriangle_t triangle;
				for ( int corner = 0; corner < 3; ++corner ) {
					const int vertex = mesh.indexes[ base + corner ];
					if ( vertex < 0 || vertex >= mesh.numVerts ) {
						return false;
					}
					const idVec3 world = mesh.verts[ vertex ].xyz * placement.axis + placement.origin;
					memcpy( triangle.points[ corner ], world.ToFloatPtr( ), sizeof( triangle.points[ corner ] ) );
				}
				triangles.Append( triangle );
			}
		}
	}
	return true;
}

static bool IsInlineSurfaceEmitter( const mapScriptRunner_t &runner ) {
	// Only the campaign branch which exports q3_mover_<source> from an
	// inline BSP model provides the native bind and source-local geometry.
	return runner.sourceEntity > 0 && runner.usableModel > 0 && runner.scriptedMover && !runner.slidingDoor &&
		   runner.scriptedModel[ 0 ] == '\0' && runner.alternateModel[ 0 ] == '\0';
}

static bool HasPlayerBryarSceneBundle( );

static bool HasPlayerE11SceneBundle( ) {
	static const char *const required[] = { "def/e11_player.def", "def/e11_view.def", "def/e11_effects.def",
											"models/jk2/weapons2/blaster_r/blaster_w.lwo" };
	for ( const char *path : required ) {
		if ( fileSystem->ReadFile( path, NULL ) <= 0 ) {
			common->Warning( "jkxQ3Convert: run jk2-player-e11 before enabling E-11 acquisition; missing '%s'", path );
			return false;
		}
	}
	return true;
}

// Dense ray grids can cast over a million rays on a retail map. Charge BSP and
// triangle traversal to a separate bounded work limit, with the same memory cap.
static const uint64_t DENSE_LIGHT_TRACE_REFERENCE_LIMIT = 1024ull * 1024ull * 1024ull;

static bool UsesDenseLightRays( const lightRaySettings_t *settings ) {
	return settings != NULL && PointTrimSegments( *settings ) > 4;
}

struct placedMd3Export_t {
	const mapScriptRunner_t &runner;
	assetSet_t				&assets;
	uint64_t				 held;
	uint64_t				&work;
	uint64_t				&output;
	float					*extents = NULL;
	const shaderLibrary_t	*shaders = NULL;
};

static bool ExportStaticMd3( const char *base, const char *member, const char *stem, idList<idStr> *published = NULL,
							 const char *entityModeShader = NULL, const placedMd3Export_t *placed = NULL,
							 bool sourcePath = false, int *modelFrames = NULL, float frameScale = 1.0f );

// World pickups use the built-in skeleton. Equipped weapons still need their
// animated meshes and attachment tags.
static bool WeaponPickup( const char *member ) {
	return !idStr::Icmp( member, "models/weapons2/blaster_r/blaster_w.glm" ) ||
		   !idStr::Icmp( member, "models/weapons2/heavy_repeater/heavy_repeater_w.glm" ) ||
		   !idStr::Icmp( member, "models/weapons2/merr_sonn/merr_sonn_w.glm" );
}

static bool ItemModel( const char *member ) {
	// The DEMP2 sphere gets a dedicated shell material, not the MD3's original surface.
	return !idStr::Icmpn( member, "models/items/", 13 ) && idStr::CheckExtension( member, ".md3" ) &&
		   idStr::Icmp( member, "models/items/sphere.md3" ) != 0;
}

// CG_Chunks and scripted debris select models at runtime. Export the whole
// winning directory, including meshes absent from the current map list.
static bool ChunkModel( const char *member ) {
	return !idStr::Icmpn( member, "models/chunks/", 14 ) && idStr::CheckExtension( member, ".md3" );
}

static bool StaticRetailModel( const char *member ) {
	return ItemModel( member ) || ChunkModel( member );
}

static bool SceneryModel( const char *member ) {
	return !idStr::Icmpn( member, "models/map_objects/", 19 ) && idStr::CheckExtension( member, ".md3" );
}

// Keep the retail model hierarchy. Source subdirectories disambiguate equal basenames.
static idStr StaticModelPath( const char *member, const idVec3 &scale ) {
	idStr path = outputNamespace.academy || StaticRetailModel( member ) || WeaponPickup( member )
					 ? outputNamespace.Assets( "models" ) + ( member + 7 )
					 : idStr( member );
	path.StripFileExtension( );
	if ( scale != idVec3( 1, 1, 1 ) ) {
		if ( scale.x == scale.y && scale.x == scale.z ) {
			path += va( "_%.9gx", scale.x );
		} else {
			path += va( "_x%.9gy%.9gz%.9g", scale.x, scale.y, scale.z );
		}
	}
	return path + ".lwo";
}
