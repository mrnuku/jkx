// Copyright (C) 2026 JKX
static bool SameModelFile( const char *first, const char *second ) {
	idFileLocal left( fileSystem->OpenFileRead( first ) );
	idFileLocal right( fileSystem->OpenFileRead( second ) );
	if ( !static_cast<idFile *>( left ) || !static_cast<idFile *>( right ) || left->Length( ) != right->Length( ) ) {
		return false;
	}
	char a[ 8192 ];
	char b[ sizeof( a ) ];
	for ( int remaining = left->Length( ); remaining > 0; ) {
		const int chunk = Min( remaining, int( sizeof( a ) ) );
		if ( left->Read( a, chunk ) != chunk || right->Read( b, chunk ) != chunk || memcmp( a, b, chunk ) != 0 ) {
			return false;
		}
		remaining -= chunk;
	}
	return true;
}

static bool ExportStaticMd3( const char *base, const char *member, const char *stem, idList<idStr> *published,
							 const char *entityModeShader, const placedMd3Export_t *placed, bool sourcePath,
							 int *modelFrames, float frameScale ) {
	char logical[ 512 ];
	if ( ( !sourcePath && ( !idGameDirPolicy::IsPortableSegment( stem ) || strlen( stem ) > 180 ) ) ||
		 !archiveView_t::Normalize( member, logical ) || idStr::Cmpn( logical, "models/", 7 ) != 0 ||
		 !idStr::CheckExtension( logical, ".md3" ) ) {
		common->Warning( "jkxQ3Convert: expected a models/ MD3 member and a portable output stem" );
		return false;
	}
	const idVec3 scale = placed == NULL ? idVec3( 1, 1, 1 )
										: idVec3( placed->runner.placedScale[ 0 ], placed->runner.placedScale[ 1 ],
												  placed->runner.placedScale[ 2 ] );
	idStr output = sourcePath ? StaticModelPath( logical, scale ) : outputNamespace.Assets( "models" ) + stem + ".lwo";
	if ( modelFrames ) {
		if ( !sourcePath || scale != idVec3( 1, 1, 1 ) ) {
			return false;
		}
		output = StaticModelPath( logical, idVec3( frameScale, frameScale, frameScale ) );
		output.SetFileExtension( "md3" );
	}
	const idStr pending = output + ".pending";
	const bool	exists	= fileSystem->ReadFile( output, NULL ) >= 0;
	if ( ( exists && !sourcePath ) || fileSystem->ReadFile( pending, NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: MD3 output already exists: %s", output.c_str( ) );
		return false;
	}
	// Only the installer owns this table. Loose files and independent exports
	// must still prove byte identity. A scene remap needs the source surfaces.
	conversionContext_t &context = ConversionContext( );
	conversionContext_t *parent	 = context.recipe;
	if ( parent && parent != &context && sourcePath && !entityModeShader && scale == idVec3( 1, 1, 1 ) &&
		 ( StaticRetailModel( logical ) || SceneryModel( logical ) ) && !context.mods.Num( ) &&
		 context.output.academy == parent->recipeAcademy && !parent->sourceRoot.Cmp( base ) &&
		 ( !outputNamespace.modelRemaps || !outputNamespace.modelRemaps->Num( ) ) &&
		 ( !placed || ( !placed->runner.placedAngles[ 0 ] && !placed->runner.placedAngles[ 1 ] &&
						!placed->runner.placedAngles[ 2 ] ) ) ) {
		for ( int i = 0; i < parent->items.Num( ); ++i ) {
			const boundItem_t &item = parent->items[ i ];
			if ( item.member.Cmp( logical ) ) {
				continue;
			}
			const int frames = parent->animatedScenery.GetInt( logical );
			if ( ( frames > 1 ) != ( modelFrames != NULL ) || ( modelFrames && frameScale != 1.0f ) ) {
				break;
			}
			if ( !exists ) {
				common->Warning( "jkxQ3Convert: missing installed model binding %s", output.c_str( ) );
				return false;
			}
			if ( placed && placed->extents ) {
				memcpy( placed->extents, item.extents, sizeof( item.extents ) );
			}
			if ( modelFrames ) {
				*modelFrames = frames;
			}
			if ( SceneryModel( logical ) ) {
				++parent->sceneryUses;
			} else if ( ChunkModel( logical ) ) {
				++parent->chunkUses;
			} else {
				++parent->itemUses;
			}
			return true;
		}
	}
	assetSet_t			  localAssets;
	assetSet_t			 &assets = placed != NULL ? placed->assets : localAssets;
	assetReference_t	  reference;
	idList<unsigned char> bytes;
	bspSettings_t		  limits;
	const uint64_t		  held = placed != NULL ? placed->held : 0;
	const shaderLibrary_t *shaders	   = placed ? placed->shaders : NULL;
	const uint64_t		   shaderBytes = shaders ? shaders->MemoryBytes( ) : 0;
	if ( held >= limits.memoryLimit || shaderBytes >= limits.memoryLimit - held ) {
		return false;
	}
	limits.memoryLimit -= size_t( held + shaderBytes );
	if ( placed != NULL ) {
		limits.maximumReferences = placed->work;
	}
	if ( ( placed == NULL && !OpenSources( base, assets, limits ) ) || !assets.Find( logical, reference ) ||
		 !assets.Read( reference, bytes, 64u * 1024u * 1024u ) || assets.MemoryBytes( ) >= limits.memoryLimit ||
		 assets.Diagnostic( ).references > limits.maximumReferences ) {
		common->Warning( "jkxQ3Convert: cannot read retail MD3 %s", logical );
		return false;
	}
	limits.memoryLimit -= size_t( assets.MemoryBytes( ) );
	limits.maximumReferences -= assets.Diagnostic( ).references;
	idList<surfaceMesh_t> meshes;
	// CG_CreateModelFromSpawnEnt doesn't advance a static model's frame.
	// Validate the full frame table but export only frame zero for this pose.
	int staticFrames = 0;
	int *frameCount = modelFrames;
	if ( !modelFrames && placed &&
		 ( placed->runner.placedFrameZero || ( outputNamespace.academy && placed->runner.placedScenery ) ) ) {
		frameCount = &staticFrames;
	}
	if ( !ReadStaticMd3( bytes.Ptr( ), bytes.Num( ), limits, meshes, frameCount ) ) {
		common->Warning( "jkxQ3Convert: malformed or unsupported static MD3 %s", logical );
		return false;
	}
	if ( placed && placed->extents ) {
		// R_ModelBounds reports frame zero. ReadStaticMd3 validated the frame
		// table above. Preserve unscaled sizes for repeated model instances.
		const unsigned char *frame = bytes.Ptr( ) + ReadLittleUInt32( bytes.Ptr( ) + 92 );
		for ( int axis = 0; axis < 3; ++axis ) {
			const float extent = ReadLittleFloat32( frame + 12 + axis * 4 ) - ReadLittleFloat32( frame + axis * 4 );
			if ( !bspView_t::FloatIsFinite( extent ) ) {
				return false;
			}
			placed->extents[ axis ] = extent;
		}
	}
	if ( !modelFrames ) {
		bytes.Clear( );
	}

	uint64_t meshBytes = bytes.Num( ) + uint64_t( meshes.NumAllocated( ) ) * sizeof( surfaceMesh_t );
	uint64_t work	   = limits.maximumReferences;
	for ( int i = 0; i < meshes.Num( ); ++i ) {
		const surfaceMesh_t &mesh = meshes[ i ];
		meshBytes += uint64_t( mesh.vertices.NumAllocated( ) ) * sizeof( meshVertex_t ) +
					 uint64_t( mesh.indices.NumAllocated( ) ) * sizeof( int );
		work -= 1 + uint64_t( mesh.vertices.Num( ) ) + uint64_t( mesh.indices.Num( ) );
	}
	if ( placed != NULL || sourcePath ) {
		const idMat3 axis		  = placed == NULL
										? mat3_identity
										: idAngles( placed->runner.placedAngles[ 0 ], placed->runner.placedAngles[ 1 ],
													placed->runner.placedAngles[ 2 ] )
											  .ToMat3( );
		const float	 factors[ 3 ] = { scale.x, scale.y, scale.z };
		const float rows[ 3 ][ 3 ] = { { axis[ 0 ].x, axis[ 0 ].y, axis[ 0 ].z },
									   { axis[ 1 ].x, axis[ 1 ].y, axis[ 1 ].z },
									   { axis[ 2 ].x, axis[ 2 ].y, axis[ 2 ].z } };
		if ( !TransformStaticMd3( meshes, factors, rows, limits, work ) ) {
			return false;
		}
	}
	uint64_t			 outputBudget = placed != NULL ? placed->output : 512u * 1024u * 1024u;
	idList<idStr>		 owned;
	idList<idStr>		 names;
	idList<const char *> materials;
	lwoReport_t			 report;
	bool				 staged = false;
	const idStr			 sharedStem = va( "md3_%08x", MD4_BlockChecksum( logical, strlen( logical ) ) );
	bool				 success =
		BindStaticMd3Materials( assets, meshes, sourcePath ? sharedStem.c_str( ) : stem, meshBytes + held, names,
								materials, owned, work, outputBudget, entityModeShader, false, sourcePath, shaders );
	if ( success && modelFrames ) {
		report				= lwoReport_t( );
		report.bytesWritten = bytes.Num( );
		report.materials	= materials.Num( );
		success				= report.bytesWritten <= outputBudget && BindMd3Frames( bytes, materials, frameScale );
		if ( success ) {
			idFileLocal destination( fileSystem->OpenFileWrite( pending.c_str( ) ) );
			staged = static_cast<idFile *>( destination ) != NULL;
			success =
				staged && destination->Write( bytes.Ptr( ), bytes.Num( ) ) == bytes.Num( ) && destination->Sync( );
		}
	} else if ( success ) {
		lwoSettings_t settings;
		settings.geometry.limits				   = limits;
		settings.geometry.limits.maximumReferences = work;
		settings.outputLimit					   = outputBudget;
		settings.materialNames					   = materials.Ptr( );
		settings.materialNameCount				   = materials.Num( );
		idFileLocal destination( fileSystem->OpenFileWrite( pending.c_str( ) ) );
		staged	= static_cast<idFile *>( destination ) != NULL;
		success = staged && WriteLwoStaticMeshes( meshes, *destination, settings, report ) && destination->Sync( );
	}
	if ( success && exists ) {
		success = SameModelFile( pending, output ) && fileSystem->RemoveFileChecked( pending );
	} else if ( success ) {
		success = fileSystem->ReadFile( output, NULL ) < 0 && fileSystem->PromoteFile( pending, output );
	}
	if ( !success ) {
		bool cleaned = true;
		if ( staged ) {
			cleaned = fileSystem->RemoveFileChecked( pending.c_str( ) );
		}
		for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
			cleaned &= fileSystem->RemoveFileChecked( owned[ i ].c_str( ) );
		}
		common->Warning( "jkxQ3Convert: MD3 export failed for %s (LWO error %d, cleanup %s)", logical,
						 int( report.error ), cleaned ? "complete" : "incomplete" );
		return false;
	}
	if ( placed != NULL ) {
		placed->work   = work - report.references;
		placed->output = outputBudget - report.bytesWritten;
	}
	if ( published != NULL ) {
		for ( int i = 0; i < owned.Num( ); ++i ) {
			published->Append( owned[ i ] );
		}
		if ( !exists ) {
			published->Append( output );
		}
	}
	common->Printf( "jkxQ3Convert: exported MD3 %s -> %s (%u vertices, %u triangles, %d native materials)\n", logical,
					output.c_str( ), unsigned( report.vertices ), unsigned( report.triangles ), report.materials );
	return true;
}
