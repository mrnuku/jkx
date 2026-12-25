static bool ReadVerifiedStaticOccluderMap( const idStr &inputBase, const bspSettings_t &limits, idMapFile &nativeMap ) {
	idStr alternate = inputBase;
	alternate.SetFileExtension( MD5R_PROC_FILE_EXT );
	const idStr classic = inputBase + ".proc";
	if ( GridPathExists( alternate ) || GridPathExists( alternate + Lexer::sCompiledFileSuffix ) ||
		 GridPathExists( classic + Lexer::sCompiledFileSuffix ) ||
		 GridPathExists( inputBase + ".map" + Lexer::sCompiledFileSuffix ) || GridPathExists( inputBase + ".ent" ) ||
		 GridPathExists( inputBase + ".entx" ) ) {
		common->Warning( "jkxQ3Convert: static model trimming requires a text MAP and classic PROC without overrides" );
		return false;
	}
	if ( !nativeMap.Parse( inputBase, true, false, false ) ) {
		return false;
	}
	{
		idFileLocal			 file( fileSystem->OpenFileRead( classic, false ) );
		procAreaView_t		 ownership;
		procAreaDiagnostic_t diagnostic;
		if ( static_cast<idFile *>( file ) == NULL ||
			 !ReadProcAreas( *file, nativeMap.GetGeometryCRC( ), limits, ownership, diagnostic ) ) {
			common->Warning( "jkxQ3Convert: static model trimming requires a matching compiled PROC (error %d)",
							 int( diagnostic.error ) );
			return false;
		}
	}
	return true;
}

static bool CollectRetainedStaticTrace( const idStr &inputBase, const bspSettings_t &limits, uint64_t &work,
										idList<staticOccluderTriangle_t> &native, uint64_t &modelBytes ) {
	idMapFile nativeMap;
	return ReadVerifiedStaticOccluderMap( inputBase, limits, nativeMap ) &&
		   CollectNativeStaticOccluders( nativeMap, limits, work, native, modelBytes );
}

static bool ReadSceneStaticOccluders( const char *reference, const idList<unsigned char> &source, idMapFile &nativeMap,
									  uint64_t &mapBytes ) {
	if ( !idGameDirPolicy::IsPortableSegment( reference ) || strchr( reference, '.' ) != NULL ||
		 strlen( reference ) > 100 ) {
		common->Warning( "jkxQ3Convert: static occluder reference must be a portable map stem" );
		return false;
	}
	const idStr inputBase = outputNamespace.Map( reference );
	char		hash[ 65 ];
	HashSourceBytes( source, hash );
	const idStr header = va( "{\n\"version\":1,\n\"stringEncoding\":\"source-bytes-as-U+0000-U+00FF\",\n"
							 "\"sourceBspSha256\":\"%s\",",
							 hash );
	{
		idFileLocal provenance( fileSystem->OpenFileRead( inputBase + ".entities.json", false ) );
		char		prefix[ 256 ];
		if ( static_cast<idFile *>( provenance ) == NULL ||
			 provenance->Read( prefix, header.Length( ) ) != header.Length( ) ||
			 memcmp( prefix, header.c_str( ), header.Length( ) ) != 0 ) {
			common->Warning( "jkxQ3Convert: static occluder reference BSP does not match map provenance" );
			return false;
		}
	}
	bspSettings_t limits;
	const int	  length = fileSystem->ReadFile( inputBase + ".map", NULL );
	if ( length <= 0 || length > 64 * 1024 * 1024 ) {
		common->Warning( "jkxQ3Convert: static occluder reference map is missing or exceeds its size limit" );
		return false;
	}
	mapBytes			= uint64_t( length ) * 3;
	const uint64_t held = uint64_t( source.Num( ) ) + mapBytes;
	if ( held >= limits.memoryLimit ) {
		return false;
	}
	limits.memoryLimit -= size_t( held );
	return ReadVerifiedStaticOccluderMap( inputBase, limits, nativeMap );
}

static bool ClassifyRetainedWorld( const char *base, const bspView_t &bsp, const bspSettings_t &budget, uint64_t &work,
								   idList<bool> &opaque ) {
	bspModel_t		   model;
	const int		   count = bsp.RecordCount( LUMP_SHADERS );
	const uint64_t	   held	 = uint64_t( bsp.FileBytes( ) ) + uint64_t( count ) * 2 * sizeof( bool ) + 4096;
	if ( !bsp.ReadModel( 0, model ) || held >= budget.memoryLimit ||
		 uint64_t( model.surfaceCount ) + uint64_t( count ) > work ) {
		return false;
	}
	work -= uint64_t( model.surfaceCount ) + uint64_t( count );
	opaque.SetNum( count );
	for ( int i = 0; i < count; ++i ) {
		opaque[ i ] = false;
	}
	{
		bspSettings_t limits = budget;
		limits.memoryLimit -= size_t( held );
		limits.maximumReferences = work;
		assetSet_t assets;
		if ( !OpenSources( base, assets, limits ) ) {
			return false;
		}
		librarySettings_t librarySettings;
		librarySettings.shaders.limits = limits;
		shaderLibrary_t library;
		if ( !library.Open( assets, librarySettings ) || library.Diagnostic( ).references > work ) {
			return false;
		}
		work -= library.Diagnostic( ).references;
		const uint64_t libraryBytes = assets.MemoryBytes( ) + library.MemoryBytes( );
		if ( libraryBytes >= limits.memoryLimit ) {
			return false;
		}
		materialSettings_t material;
		material.limits = limits;
		material.limits.memoryLimit -= size_t( libraryBytes );
		idList<bool> classified;
		classified.SetNum( count );
		for ( int i = 0; i < count; ++i ) {
			classified[ i ] = false;
		}
		for ( int i = 0; i < model.surfaceCount; ++i ) {
			bspSurface_t surface;
			if ( ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) ||
				 !bsp.ReadSurface( model.firstSurface + i, surface ) || surface.shader < 0 ||
				 surface.shader >= count ) {
				return false;
			}
			if ( surface.type == MST_FLARE || ( surface.type != MST_PATCH && surface.indexCount == 0 ) ||
				 classified[ surface.shader ] ) {
				continue;
			}
			bspShader_t shader;
			if ( !bsp.ReadShader( surface.shader, shader ) ||
				 !ClassifyTriangleOccluder( shader, library, material, work, opaque[ surface.shader ] ) ) {
				return false;
			}
			classified[ surface.shader ] = true;
		}
	}
	return true;
}

static bool BuildRetainedLightTrace( const idStr &inputBase, const bspView_t &bsp, mapSettings_t &settings,
									 bool includeStatic, const char *retailBase, worldTriangleTrace_t &trace ) {
	geometrySettings_t geometry = settings.geometry;
	uint64_t		   work		= geometry.limits.maximumReferences;
	idList<bool>	   opaque;
	if ( retailBase != NULL && !ClassifyRetainedWorld( retailBase, bsp, geometry.limits, work, opaque ) ) {
		return false;
	}
	const uint64_t opacityBytes = uint64_t( opaque.NumAllocated( ) ) * sizeof( bool );
	if ( opacityBytes >= geometry.limits.memoryLimit ) {
		return false;
	}
	geometry.limits.memoryLimit -= size_t( opacityBytes );
	uint64_t						 modelBytes = 0;
	idList<staticOccluderTriangle_t> native;
	if ( includeStatic && !CollectRetainedStaticTrace( inputBase, geometry.limits, work, native, modelBytes ) ) {
		return false;
	}
	const uint64_t nativeBytes = modelBytes + uint64_t( native.NumAllocated( ) ) * sizeof( staticOccluderTriangle_t );
	if ( nativeBytes >= geometry.limits.memoryLimit ) {
		return false;
	}
	geometry.limits.memoryLimit -= size_t( nativeBytes );
	if ( !trace.Build( bsp, opaque.Ptr( ), opaque.Num( ), geometry, work, includeStatic ? &native : NULL ) ||
		 modelBytes + trace.MemoryBytes( ) >= settings.geometry.limits.memoryLimit ) {
		return false;
	}
	settings.geometry.limits.memoryLimit -= size_t( modelBytes + trace.MemoryBytes( ) );
	settings.geometry.limits.maximumReferences = work;
	settings.worldTriangles					   = &trace;
	const char *scope = retailBase == NULL ? "native static" : ( includeStatic ? "world and native static" : "world" );
	common->Printf( "jkxQ3Convert: retained light occlusion indexed %d opaque %s triangles\n", trace.TriangleCount( ),
					scope );
	return true;
}

static void MakeLightOverlapVariant( const idCmdArgs &args ) {
	const char *inputStem  = args.Argv( 2 );
	const char *outputStem = args.Argv( 3 );
	const char *countText  = args.Argv( 4 );
	char	   *end		   = NULL;
	const long	count	   = strtol( countText, &end, 10 );
	const char *shadowMode = args.Argv( 5 );
	const char *fraction   = args.Argv( 6 );
	const char *radius	   = NULL;
	if ( idStr::Cmp( fraction, "1" ) == 0 ) {
		radius = "1024";
	} else if ( idStr::Cmp( fraction, "1/3" ) == 0 ) {
		radius = "341.333333";
	} else if ( idStr::Cmp( fraction, "1/2" ) == 0 ) {
		radius = "512";
	} else if ( idStr::Cmp( fraction, "2/3" ) == 0 ) {
		radius = "682.666667";
	}
	if ( !idGameDirPolicy::IsPortableSegment( inputStem ) || !idGameDirPolicy::IsPortableSegment( outputStem ) ||
		 strchr( inputStem, '.' ) != NULL || strchr( outputStem, '.' ) != NULL || strlen( inputStem ) > 100 ||
		 strlen( outputStem ) > 100 || idStr::Icmp( inputStem, outputStem ) == 0 || countText == end || *end != '\0' ||
		 count < 0 || count > 25 || radius == NULL ||
		 ( idStr::Cmp( shadowMode, "on" ) != 0 && idStr::Cmp( shadowMode, "off" ) != 0 ) ) {
		common->Warning( "jkxQ3Convert: invalid light-overlap variant settings" );
		return;
	}
	const idStr input	   = outputNamespace.Map( inputStem ) + ".map";
	const idStr output	   = outputNamespace.Map( outputStem ) + ".map";
	const int	inputBytes = fileSystem->ReadFile( input, NULL );
	if ( inputBytes <= 0 || inputBytes > 32 * 1024 * 1024 || GridPathExists( output ) ||
		 GridPathExists( output + ".pending" ) ) {
		common->Warning( "jkxQ3Convert: light-overlap input missing or too large, or output already exists" );
		return;
	}
	idMapFile map;
	if ( GridPathExists( input + Lexer::sCompiledFileSuffix ) || !map.Parse( input, true, false, false ) ||
		 map.GetNumEntities( ) == 0 ||
		 idStr::Icmp( map.GetEntity( 0 )->epairs.GetString( "classname" ), "worldspawn" ) != 0 ) {
		common->Warning( "jkxQ3Convert: light-overlap requires a native text MAP with worldspawn" );
		return;
	}
	map.RemoveEntities( "light" );
	map.RemoveEntities( "info_player_start" );
	idDict	   &world			= map.GetEntity( 0 )->epairs;
	const idStr spawnOrigin		= world.GetString( "q3_overlap_spawn_origin" );
	const idStr spawnYaw		= world.GetString( "q3_overlap_spawn_yaw" );
	const idStr emitterOrigin	= world.GetString( "q3_overlap_light_origin" );
	const idStr emitterMaterial = world.GetString( "q3_overlap_light_material" );
	if ( spawnOrigin.IsEmpty( ) || spawnYaw.IsEmpty( ) || emitterOrigin.IsEmpty( ) || emitterMaterial.IsEmpty( ) ) {
		common->Warning(
			"jkxQ3Convert: light-overlap requires spawn origin, yaw, light origin and material in worldspawn" );
		return;
	}
	world.Delete( "q3_overlap_spawn_origin" );
	world.Delete( "q3_overlap_spawn_yaw" );
	world.Delete( "q3_overlap_light_origin" );
	world.Delete( "q3_overlap_light_material" );
	for ( int i = 1; i < map.GetNumEntities( ); ++i ) {
		idDict	   &epairs	  = map.GetEntity( i )->epairs;
		const char *classname = epairs.GetString( "classname" );
		if ( idStr::Icmp( classname, "func_door" ) == 0 || idStr::Icmp( classname, "func_mover" ) == 0 ) {
			epairs.Set( "classname", "func_static" );
		}
		if ( idStr::Icmpn( epairs.GetString( "name" ), "overlap_", 12 ) == 0 ) {
			common->Warning( "jkxQ3Convert: light-overlap input already uses reserved entity names" );
			return;
		}
	}
	idMapEntity *spawn = new idMapEntity;
	spawn->epairs.Set( "classname", "info_player_start" );
	spawn->epairs.Set( "origin", spawnOrigin );
	spawn->epairs.Set( "angle", spawnYaw );
	map.AddEntity( spawn );
	for ( int i = 0; i < count; ++i ) {
		idMapEntity *light = new idMapEntity;
		light->epairs.Set( "classname", "light" );
		light->epairs.Set( "name", va( "overlap_%d", i ) );
		light->epairs.Set( "origin", emitterOrigin );
		light->epairs.Set( "light_radius", va( "%s %s %s", radius, radius, radius ) );
		light->epairs.Set( "_color", "0.04 0.04 0.04" );
		light->epairs.Set( "texture", emitterMaterial );
		light->epairs.SetBool( "noshadows", idStr::Cmp( shadowMode, "off" ) == 0 );
		light->epairs.Set( "overlap_test", "1" );
		map.AddEntity( light );
	}
	idFile_Memory contents;
	contents.Printf( "Version %d\n", CURRENT_MAP_VERSION );
	for ( int i = 0; i < map.GetNumEntities( ); ++i ) {
		if ( !map.GetEntity( i )->Write( &contents, i ) ) {
			common->Warning( "jkxQ3Convert: light-overlap could not serialize entity %d", i );
			return;
		}
	}
	if ( !PublishGeneratedFile( output, contents.GetDataPtr( ), contents.Length( ) ) ) {
		common->Warning( "jkxQ3Convert: light-overlap could not write %s", output.c_str( ) );
		return;
	}
	common->Printf( "jkxQ3Convert: light-overlap wrote %s (%ld lights, shadows %s, radius %s)\n", output.c_str( ),
					count, shadowMode, radius );
}

struct fixtureReplacement_t {
	int	  sourceEntity	= -1;
	int	  fixtureEntity = -1;
	idStr text;
};

static void AppendFixtureVector( idStr &text, const char *key, const float value[ 3 ] ) {
	text.Append(
		va( "\"%s\" \"%.9g %.9g %.9g\"\n", key, double( value[ 0 ] ), double( value[ 1 ] ), double( value[ 2 ] ) ) );
}

static bool SpliceFixtureLights( const idList<char> &original, const idList<fixtureReplacement_t> &replacements,
								 const idList<int> &removals, int &removedCount, idFile_Memory &result,
								 const bspSettings_t &limits ) {
	removedCount = 0;
	Lexer lexer( LEXFL_NOFATALERRORS | LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS );
	lexer.LoadMemory( original.Ptr( ), original.Num( ), "fixture refresh" );
	idToken token;
	if ( !lexer.ExpectTokenString( "Version" ) || !lexer.ExpectTokenString( "3" ) ) {
		return false;
	}
	idList<bool> found;
	found.SetNum( replacements.Num( ) );
	for ( int i = 0; i < found.Num( ); ++i ) {
		found[ i ] = false;
	}
	int		 cursor = 0;
	uint64_t work	= limits.maximumReferences;
	while ( lexer.ReadToken( &token ) ) {
		const int begin = lexer.GetLastWhiteSpaceEnd( );
		if ( token != "{" ) {
			return false;
		}
		int	   depth = 1;
		idStr  name;
		idStr  classname;
		idStr  parent;
		idDict fields;
		bool   fixtureHead = false;
		while ( depth > 0 ) {
			if ( work-- == 0 || ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) ||
				 !lexer.ReadToken( &token ) ) {
				return false;
			}
			if ( token.type == TT_PUNCTUATION ) {
				depth += token == "{" ? 1 : token == "}" ? -1 : 0;
			} else if ( depth == 1 ) {
				idToken value;
				if ( token.type != TT_STRING || !lexer.ReadToken( &value ) || value.type != TT_STRING ) {
					return false;
				}
				fields.Set( token, value );
				if ( token == "parent_light" ) {
					parent = value;
				}
				if ( token == "name" ) {
					name = value;
				} else if ( token == "classname" ) {
					classname = value;
				} else if ( token == "q3_model_fixture" ) {
					fixtureHead = true;
				}
			}
		}
		bool removed = false;
		for ( int i = 0; i < removals.Num( ); ++i ) {
			if ( name != va( "q3_light_%d", removals[ i ] ) ) {
				continue;
			}
			if ( classname != "light" || fields.GetInt( "q3_source_entity", "-1" ) != removals[ i ] ||
				 result.Write( original.Ptr( ) + cursor, begin - cursor ) != begin - cursor ) {
				return false;
			}
			cursor = lexer.GetFileOffset( );
			++removedCount;
			removed = true;
			break;
		}
		if ( removed ) {
			continue;
		}
		bool replaced = false;
		for ( int i = 0; i < replacements.Num( ); ++i ) {
			const fixtureReplacement_t &replacement = replacements[ i ];
			const idStr					primary		= va( "q3_light_%d", replacement.sourceEntity );
			if ( name == primary || ( fixtureHead && name == primary + "_head1" ) ) {
				if ( classname != "light" ||
					 result.Write( original.Ptr( ) + cursor, begin - cursor ) != begin - cursor ) {
					return false;
				}
				if ( name == primary ) {
					if ( found[ i ] || result.Write( replacement.text.c_str( ), replacement.text.Length( ) ) !=
										   replacement.text.Length( ) ) {
						return false;
					}
					found[ i ] = true;
				}
				cursor	 = lexer.GetFileOffset( );
				replaced = true;
				break;
			}
		}
		if ( replaced ) {
			continue;
		}
		// A selected child must be replaced before releasing any parent's other children.
		for ( int i = 0; i < replacements.Num( ) + removals.Num( ); ++i ) {
			const int parentEntity =
				i < replacements.Num( ) ? replacements[ i ].sourceEntity : removals[ i - replacements.Num( ) ];
			const idStr primary = va( "q3_light_%d", parentEntity );
			if ( classname == "light" && parent == primary ) {
				// A projector is no longer an omni parent for its former children.
				fields.Delete( "light_group" );
				fields.Delete( "parent_light" );
				fields.Delete( "q3_parent_overlap" );
				if ( idStr::FindText( fields.GetString( "texture" ), "/sublight_fit" ) >= 0 ) {
					fields.Delete( "texture" );
				}
				idStr restored = "{\n";
				for ( int field = 0; field < fields.GetNumKeyVals( ); ++field ) {
					const idKeyValue &pair = *fields.GetKeyVal( field );
					restored.Append( va( "\"%s\" \"%s\"\n", pair.GetKey( ).c_str( ), pair.GetValue( ).c_str( ) ) );
				}
				restored.Append( "}\n" );
				if ( result.Write( original.Ptr( ) + cursor, begin - cursor ) != begin - cursor ||
					 result.Write( restored.c_str( ), restored.Length( ) ) != restored.Length( ) ) {
					return false;
				}
				cursor = lexer.GetFileOffset( );
				break;
			}
		}
	}
	for ( int i = 0; i < found.Num( ); ++i ) {
		if ( !found[ i ] ) {
			common->Warning( "jkxQ3Convert: fixture source light %d absent from native map",
							 replacements[ i ].sourceEntity );
			return false;
		}
	}
	return !lexer.HadError( ) &&
		   result.Write( original.Ptr( ) + cursor, original.Num( ) - cursor ) == original.Num( ) - cursor;
}

static bool ExportFixtureRamp( const idStr &path, const modelLightSettings_t &profile, const lightProjector_t &spot,
							   bool depth, const surfaceMesh_t *lensMesh, const fixtureLens_t *lens,
							   const idList<byte> &mask, int maskWidth, int maskHeight, float maskPeak,
							   const bspSettings_t &limits, uint64_t &work ) {
	const int	 width	= depth ? 1024 : 256;
	const int	 height = depth ? 1 : 256;
	idList<byte> image;
	image.SetNum( 18 + width * height * 3 );
	memset( image.Ptr( ), 0, image.Num( ) );
	image[ 2 ]	= 2;
	image[ 12 ] = byte( width & 255 );
	image[ 13 ] = byte( width >> 8 );
	image[ 14 ] = byte( height & 255 );
	image[ 15 ] = byte( height >> 8 );
	image[ 16 ] = 24;
	image[ 17 ] = 32;
	for ( int y = 0; y < height; ++y ) {
		if ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
			return false;
		}
		for ( int x = 0; x < width; ++x ) {
			const float u = ( x + 0.5f ) / width;
			const float v = ( y + 0.5f ) / height;
			float		value;
			if ( depth ) {
				const float distance  = spot.nearDepth + u * ( spot.farDepth - spot.nearDepth );
				const float remaining = Max( 0.0f, 1.0f - distance / profile.range );
				value				  = remaining * remaining;
			} else {
				const float sx		  = 2 * u - 1;
				const float sy		  = 2 * v - 1;
				const float remaining = profile.rectangularMask
											? Max( 0.0f, 1.0f - sx * sx ) * Max( 0.0f, 1.0f - sy * sy )
											: Max( 0.0f, 1.0f - sx * sx - sy * sy );
				value				  = remaining * remaining;
				float		   uv[ 2 ];
				const uint64_t cost = lensMesh != NULL ? uint64_t( lensMesh->indices.Num( ) ) + 4 : 4;
				if ( work < cost || lensMesh == NULL || lens == NULL || maskWidth <= 0 || maskHeight <= 0 ||
					 maskPeak <= 0 ) {
					return false;
				}
				work -= cost;
				if ( !FixtureLensUv( *lensMesh, *lens, spot, u, v, uv ) ) {
					value = 0;
				} else {
					if ( profile.repeatMask ) {
						uv[ 0 ] -= floorf( uv[ 0 ] );
						uv[ 1 ] -= floorf( uv[ 1 ] );
					}
					const float px = idMath::ClampFloat( 0, float( maskWidth - 1 ), uv[ 0 ] * maskWidth - .5f );
					const float py = idMath::ClampFloat( 0, float( maskHeight - 1 ), uv[ 1 ] * maskHeight - .5f );
					const int	ix = int( px );
					const int	iy = int( py );
					float		brightness = 0;
					for ( int row = 0; row < 2; ++row ) {
						for ( int col = 0; col < 2; ++col ) {
							const int offset =
								4 * ( Min( iy + row, maskHeight - 1 ) * maskWidth + Min( ix + col, maskWidth - 1 ) );
							const float weight =
								( col == 0 ? 1 - ( px - ix ) : px - ix ) * ( row == 0 ? 1 - ( py - iy ) : py - iy );
							const float luminance =
								.2126f * mask[ offset ] + .7152f * mask[ offset + 1 ] + .0722f * mask[ offset + 2 ];
							brightness += weight * luminance / maskPeak;
						}
					}
					value *= powf( idMath::ClampFloat( 0, 1, brightness ), profile.maskContrast );
				}
			}
			if ( x == 0 || x == width - 1 || ( !depth && ( y == 0 || y == height - 1 ) ) ) {
				value = 0;
			}
			const int pixel = 18 + ( y * width + x ) * 3;
			image[ pixel ] = image[ pixel + 1 ] = image[ pixel + 2 ] = byte( value * 255 + 0.5f );
		}
	}
	return PublishGeneratedFile( path, image.Ptr( ), image.Num( ) );
}

static bool AppendSurfaceFixtureLights( const bspView_t &bsp, retainedLightSet_t &lights, assetSet_t &assets,
										const procAreaView_t &areas, const char *outputStem,
										const bspSettings_t &limits, uint64_t &work,
										idList<fixtureReplacement_t> &replacements, idStrList &owned, idStr &materials,
										idStr &report, int &heads ) {
	bspModel_t world;
	if ( !bsp.ReadModel( 0, world ) ) {
		return false;
	}
	for ( int si = world.firstSurface; si < world.firstSurface + world.surfaceCount; ++si ) {
		if ( work == 0 || ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) ) {
			return false;
		}
		--work;
		bspSurface_t surface;
		bspShader_t	 shader;
		if ( !bsp.ReadSurface( si, surface ) || !bsp.ReadShader( surface.shader, shader ) ) {
			return false;
		}
		const modelLightSettings_t *profile = FindSurfaceFixtureSettings( shader.name );
		if ( profile == NULL || surface.type != MST_PLANAR ) {
			continue;
		}
		surfaceMesh_t	   mesh;
		geometrySettings_t geometry;
		geometry.limits = limits;
		geometryDiagnostic_t diagnostic;
		if ( !DecodeSurface( bsp, si, geometry, mesh, diagnostic ) ) {
			return false;
		}
		idVec3 center = vec3_origin;
		idVec3 normal = vec3_origin;
		if ( mesh.vertices.Num( ) == 0 ) {
			continue;
		}
		for ( int v = 0; v < mesh.vertices.Num( ); ++v ) {
			const meshVertex_t &vertex = mesh.vertices[ v ];
			center += idVec3( vertex.xyz[ 0 ], vertex.xyz[ 1 ], vertex.xyz[ 2 ] ) / mesh.vertices.Num( );
			normal += idVec3( vertex.normal[ 0 ], vertex.normal[ 1 ], vertex.normal[ 2 ] );
		}
		if ( normal.Normalize( ) < .001f ) {
			continue;
		}
		const retainedLight_t *source = NULL;
		float				   best	  = profile->associationDistance;
		float				   second = best;
		for ( int l = 0; l < lights.Count( ); ++l ) {
			if ( work == 0 ) {
				return false;
			}
			--work;
			const retainedLight_t &candidate = *lights.Light( l );
			if ( candidate.targetEntity < 0 || candidate.protectedSource || candidate.intensity <= 0 ) {
				continue;
			}
			const idVec3 delta = idVec3( candidate.origin[ 0 ], candidate.origin[ 1 ], candidate.origin[ 2 ] ) - center;
			const idVec3 direction( candidate.direction[ 0 ], candidate.direction[ 1 ], candidate.direction[ 2 ] );
			if ( delta * normal <= 0 || direction * normal < .707f ) {
				continue;
			}
			const float distance = delta.Length( );
			if ( distance < best ) {
				second = best;
				best   = distance;
				source = &candidate;
			} else if ( distance < second ) {
				second = distance;
			}
		}
		// The image is also used as decorative trim. It becomes a fixture only with
		// a uniquely associated authored spotlight, never by material alone.
		if ( source == NULL ) {
			continue;
		}
		if ( second <= best * 1.1f || replacements.Num( ) >= 256 ) {
			return false;
		}
		for ( int j = 0; j < replacements.Num( ); ++j ) {
			if ( replacements[ j ].sourceEntity == source->sourceEntity ) {
				return false;
			}
		}
		lightProjector_t spot = { };
		fixtureLens_t	 lens;
		if ( !BuildSurfaceFixtureProjector( mesh, *profile, limits, work, spot, lens ) ) {
			common->Warning( "jkxQ3Convert: rectangular fixture surface %d aperture is invalid", si );
			return false;
		}
		projectorTrim_t trim;
		bool			sides;
		if ( !TrimProjectorDepth( bsp, world, lightRaySettings_t( ), limits, work, spot, trim, NULL, si,
								  spot.nearDepth - profile->emitterClearance ) ||
			 !FitProjectorAreaSides( areas, limits, work, spot, sides, &bsp, &world, NULL, si, trim.trimmed ) ) {
			return false;
		}
		assetReference_t	  reference;
		idList<unsigned char> encoded;
		idList<byte>		  pixels;
		int					  width		 = 0;
		int					  height	 = 0;
		uint64_t			  peakMemory = 0;
		uint64_t			  imageWork	 = work;
		materialSettings_t	  imageSettings;
		imageSettings.limits = limits;
		if ( !assets.Image( profile->maskImage, reference ) ||
			 !ReadSourcePixels( assets, reference, limits.memoryLimit, encoded, pixels, width, height, work, peakMemory,
								imageWork, imageSettings ) ) {
			return false;
		}
		work	   = Min( work, imageWork );
		float peak = 0;
		for ( int pixel = 0; pixel < pixels.Num( ); pixel += 4 ) {
			peak = Max( peak, .2126f * pixels[ pixel ] + .7152f * pixels[ pixel + 1 ] + .0722f * pixels[ pixel + 2 ] );
		}
		if ( peak <= 0 ) {
			return false;
		}
		char hash[ 65 ];
		HashSourceBytes( encoded, hash );
		const idStr suffix	 = va( "/fixture_%d_0", source->sourceEntity );
		const idStr fileBase = outputNamespace.Assets( "lights" ) + outputStem + suffix;
		const idStr material = outputNamespace.Assets( "lights" ) + outputNamespace.LightStem( outputStem ) + suffix;
		const idStr zPath	 = fileBase + "_z.tga";
		const idStr xyPath	 = fileBase + "_xy.tga";
		if ( !ExportFixtureRamp( zPath, *profile, spot, true, &mesh, &lens, pixels, width, height, peak, limits,
								 work ) ) {
			return false;
		}
		owned.Append( zPath );
		if ( !ExportFixtureRamp( xyPath, *profile, spot, false, &mesh, &lens, pixels, width, height, peak, limits,
								 work ) ) {
			return false;
		}
		owned.Append( xyPath );
		materials.Append( material + "\n{\nzeroclamp\nlightFalloffImage " + material + "_z.tga\n{\nmap " + material +
						  "_xy.tga" + "\nzeroclamp\ncolored\n}\n}\n" );
		fixtureReplacement_t replacement;
		replacement.sourceEntity  = source->sourceEntity;
		replacement.fixtureEntity = -si - 1;
		replacement.text		  = va(
			"{\n\"classname\" \"light\"\n\"name\" \"q3_light_%d\"\n\"q3_source_entity\" \"%d\"\n\"q3_fixture_surface\" "
			"\"%d\"\n\"q3_light_style\" \"%d\"\n\"texture\" \"%s\"\n\"q3_light_protected\" \"1\"\n",
			source->sourceEntity, source->sourceEntity, si, source->style, material.c_str( ) );
		AppendFixtureVector( replacement.text, "origin", spot.origin );
		float color[ 3 ];
		for ( int a = 0; a < 3; ++a ) {
			color[ a ] = profile->color[ a ] * profile->intensity;
		}
		AppendFixtureVector( replacement.text, "_color", color );
		AppendFixtureVector( replacement.text, "light_target", spot.target );
		AppendFixtureVector( replacement.text, "light_right", spot.right );
		AppendFixtureVector( replacement.text, "light_up", spot.up );
		AppendFixtureVector( replacement.text, "light_start", spot.start );
		AppendFixtureVector( replacement.text, "light_end", spot.end );
		if ( source->startOff ) {
			replacement.text.Append( "\"start_off\" \"1\"\n" );
		}
		replacement.text.Append( "}\n" );
		if ( replacements.Num( ) != 0 ) {
			report.Append( "," );
		}
		report.Append( va( "\n{\"sourceSurface\":%d,\"sourceLight\":%d,\"heads\":1,\"profile\":\"%s\","
						   "\"halfAngleDegrees\":%.9g,\"intensityPerHead\":%.9g,\"attenuationRange\":%.9g,"
						   "\"maskImage\":\"%s\",\"maskSha256\":\"%s\",\"sourceIntensity\":%.9g}",
						   si, source->sourceEntity, shader.name, double( profile->halfAngleDegrees ),
						   double( profile->intensity ), double( profile->range ), profile->maskImage, hash,
						   double( source->intensity ) ) );
		replacements.Append( replacement );
		++heads;
	}
	return true;
}

static void RefreshFixtureLighting( const idCmdArgs &args, const bspView_t &bsp, const idList<unsigned char> &source ) {
	const char *inputStem  = args.Argv( 3 );
	const char *outputStem = args.Argv( 4 );
	if ( !idGameDirPolicy::IsPortableSegment( inputStem ) || !idGameDirPolicy::IsPortableSegment( outputStem ) ||
		 strchr( inputStem, '.' ) != NULL || strchr( outputStem, '.' ) != NULL ||
		 idStr::Icmp( inputStem, outputStem ) == 0 ) {
		common->Warning( "jkxQ3Convert: fixture-refresh requires distinct portable stems" );
		return;
	}
	bspSettings_t limits;
	limits.maximumReferences = DENSE_LIGHT_TRACE_REFERENCE_LIMIT;
	entityView_t	   entities;
	retainedLightSet_t lights;
	assetSet_t		   assets;
	idMapFile		   native;
	const idStr		   input  = outputNamespace.Map( inputStem );
	const idStr		   output = outputNamespace.Map( outputStem );
	char			   hash[ 65 ];
	HashSourceBytes( source, hash );
	const idStr	 expected = va( "\"sourceBspSha256\":\"%s\"", hash );
	idList<char> provenance;
	idList<char> original;
	const idStr	 paths[ 2 ] = { input + ".entities.json", input + ".map" };
	for ( int i = 0; i < 2; ++i ) {
		idFileLocal	  file( fileSystem->OpenFileRead( paths[ i ], false ) );
		idList<char> &data = i == 0 ? provenance : original;
		if ( static_cast<idFile *>( file ) == NULL || file->Length( ) <= 0 || file->Length( ) > 64 * 1024 * 1024 ) {
			common->Warning( "jkxQ3Convert: fixture-refresh input missing or oversized" );
			return;
		}
		data.SetNum( file->Length( ) + 1 );
		if ( file->Read( data.Ptr( ), data.Num( ) - 1 ) != data.Num( ) - 1 ) {
			return;
		}
		data[ data.Num( ) - 1 ] = 0;
	}
	if ( strstr( provenance.Ptr( ), expected.c_str( ) ) == NULL || GridPathExists( output + ".map" ) ||
		 !RefreshCompanionSlotsAvailable( output ) || !entities.Open( bsp ) ||
		 !lights.Open( entities, source.Num( ) ) || !OpenSources( args.Argv( 5 ), assets, limits ) ||
		 !native.Parse( input, true, false, false ) ) {
		common->Warning( "jkxQ3Convert: fixture-refresh identity, assets or output validation failed" );
		return;
	}
	original.SetNum( original.Num( ) - 1 );
	const uint64_t held =
		uint64_t( original.Num( ) ) * 3 + source.Num( ) + entities.MemoryBytes( ) + assets.MemoryBytes( );
	if ( held >= limits.memoryLimit ) {
		return;
	}
	limits.memoryLimit -= size_t( held );
	uint64_t			 work = limits.maximumReferences;
	procAreaView_t		 areas;
	procAreaDiagnostic_t areaDiagnostic;
	idFileLocal			 proc( fileSystem->OpenFileRead( input + ".proc", false ) );
	if ( static_cast<idFile *>( proc ) == NULL ||
		 !ReadProcAreas( *proc, native.GetGeometryCRC( ), limits, areas, areaDiagnostic ) ) {
		common->Warning( "jkxQ3Convert: fixture-refresh requires matching native areas" );
		return;
	}
	idList<surfaceMesh_t>		cached;
	const modelLightSettings_t *cachedProfile = NULL;
	idList<byte>				maskPixels;
	int							maskWidth	   = 0;
	int							maskHeight	   = 0;
	float						maskPeak	   = 0;
	char						maskHash[ 65 ] = { };

	idList<fixtureReplacement_t> replacements;
	idStrList					 owned;
	idStr						 materials;
	idStr						 report =
		"{\n\"version\":2,\"attenuation\":\"model-profile quadratic depth and radial falloff\",\n\"fixtures\":[";
	bool success = true;
	int	 heads	 = 0;
	for ( int entity = 0; entity < entities.Count( ) && success; ++entity ) {
		if ( work == 0 || ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) ) {
			success = false;
			break;
		}
		--work;
		const entityString_t *model = entities.Find( entity, "model" );
		if ( model == NULL ) {
			continue;
		}
		char modelName[ 1024 ];
		if ( !entities.CopyString( *model, modelName, sizeof( modelName ) ) ) {
			success = false;
			break;
		}
		const modelLightSettings_t *profile = FindModelLightSettings( modelName );
		if ( profile == NULL ) {
			continue;
		}
		if ( profile != cachedProfile ) {
			assetReference_t	  reference;
			idList<unsigned char> modelBytes;
			cached.Clear( );
			if ( !assets.Find( profile->sourceModel, reference ) ||
				 !assets.Read( reference, modelBytes, 1024 * 1024 ) ||
				 !ReadStaticMd3( modelBytes.Ptr( ), modelBytes.Num( ), limits, cached ) ) {
				success = false;
				break;
			}
			idList<unsigned char> encodedMask;
			materialSettings_t	  imageSettings;
			imageSettings.limits = limits;
			uint64_t peak		 = 0;
			uint64_t imageWork	 = work;
			if ( profile->maskImage == NULL || profile->maskContrast <= 0 ||
				 !assets.Image( profile->maskImage, reference ) ||
				 !ReadSourcePixels( assets, reference, limits.memoryLimit, encodedMask, maskPixels, maskWidth,
									maskHeight, work, peak, imageWork, imageSettings ) ) {
				success = false;
				break;
			}
			work = Min( work, imageWork );
			HashSourceBytes( encodedMask, maskHash );
			maskPeak = 0;
			for ( int pixel = 0; pixel < maskPixels.Num( ); pixel += 4 ) {
				maskPeak = Max( maskPeak, .2126f * maskPixels[ pixel ] + .7152f * maskPixels[ pixel + 1 ] +
											  .0722f * maskPixels[ pixel + 2 ] );
			}
			if ( maskPeak <= 0 ) {
				success = false;
				break;
			}
			cachedProfile = profile;
		}
		mapScriptRunner_t pose = { };
		bool			  found;
		if ( !SimplePlacedModel( entities, entity ) || !ReadPlacedModel( entities, entity, false, 0, pose ) ||
			 !entities.Vector( entity, "origin", pose.origin, found ) || !found ) {
			common->Warning( "jkxQ3Convert: fixture %d has unsupported pose", entity );
			success = false;
			break;
		}
		idList<surfaceMesh_t> meshes = cached;
		const idMat3		  axis =
			idAngles( pose.placedAngles[ 0 ], pose.placedAngles[ 1 ], pose.placedAngles[ 2 ] ).ToMat3( );
		const float rows[ 3 ][ 3 ] = { { axis[ 0 ].x, axis[ 0 ].y, axis[ 0 ].z },
									   { axis[ 1 ].x, axis[ 1 ].y, axis[ 1 ].z },
									   { axis[ 2 ].x, axis[ 2 ].y, axis[ 2 ].z } };
		if ( !TransformStaticMd3( meshes, pose.placedScale, rows, limits, work ) ) {
			success = false;
			break;
		}
		fixtureBeam_t beams[ 2 ];
		fixtureLens_t lenses[ 2 ];
		int			  beamCount = 0;
		for ( int meshIndex = 0; meshIndex < meshes.Num( ); ++meshIndex ) {
			surfaceMesh_t &mesh = meshes[ meshIndex ];
			if ( idStr::Icmp( mesh.shader.name, profile->beamMaterial ) == 0 ) {
				if ( beamCount == 2 || !BuildFixtureBeam( mesh, limits, work, beams[ beamCount ],
														  profile->maximumBeamResidualFraction ) ) {
					success = false;
					break;
				}
				++beamCount;
			}
		}
		if ( !success || beamCount != profile->headCount ) {
			common->Warning( "jkxQ3Convert: fixture %d beam reconstruction failed (%d/%d heads)", entity, beamCount,
							 profile->headCount );
			success = false;
			break;
		}
		idVec3 center  = vec3_origin;
		idVec3 forward = vec3_origin;
		for ( int j = 0; j < 2; ++j ) {
			if ( !ApplyModelLightSettings( *profile, beams[ j ].projector ) ||
				 !PlaceModelFixtureEmitter( meshes, *profile, limits, work, beams[ j ].projector, lenses[ j ] ) ) {
				common->Warning( "jkxQ3Convert: fixture %d head %d lens/clearance failed", entity, j );
				success = false;
				break;
			}
			for ( int k = 0; k < 3; ++k ) {
				beams[ j ].projector.origin[ k ] += pose.origin[ k ];
				center[ k ] += beams[ j ].projector.origin[ k ] * 0.5f;
				forward[ k ] += beams[ j ].projector.direction[ k ];
			}
		}
		if ( !success ) {
			break;
		}
		forward.Normalize( );
		float				   best		   = profile->associationDistance;
		float				   second	   = profile->associationDistance;
		const retainedLight_t *sourceLight = NULL;
		for ( int i = 0; i < lights.Count( ); ++i ) {
			if ( work-- == 0 ) {
				success = false;
				break;
			}
			const retainedLight_t &light = *lights.Light( i );
			const idVec3		   delta = idVec3( light.origin[ 0 ], light.origin[ 1 ], light.origin[ 2 ] ) - center;
			const float			   distance = delta.Length( );
			if ( light.targetEntity >= 0 || light.intensity <= 0 || light.protectedSource || delta * forward <= 0 ||
				 entities.Find( light.sourceEntity, "targetname" ) != NULL ) {
				continue;
			}
			if ( distance < best ) {
				second		= best;
				best		= distance;
				sourceLight = &light;
			} else if ( distance < second ) {
				second = distance;
			}
		}
		if ( !success || sourceLight == NULL || second <= best * 1.1f || replacements.Num( ) >= 256 ) {
			common->Warning( "jkxQ3Convert: fixture %d has missing/ambiguous retained light association", entity );
			success = false;
			break;
		}
		for ( int prior = 0; prior < replacements.Num( ); ++prior ) {
			const fixtureReplacement_t &previous = replacements[ prior ];
			if ( previous.sourceEntity == sourceLight->sourceEntity ) {
				success = false;
			}
		}
		if ( !success ) {
			break;
		}
		fixtureReplacement_t replacement;
		replacement.sourceEntity  = sourceLight->sourceEntity;
		replacement.fixtureEntity = entity;
		const float range		  = profile->range;
		for ( int j = 0; j < 2 && success; ++j ) {
			lightProjector_t &spot = beams[ j ].projector;
			projectorTrim_t	  trim;
			bool			  sides;
			bspModel_t		  world;
			if ( range <= spot.nearDepth || !bsp.ReadModel( 0, world ) ||
				 !TrimProjectorDepth( bsp, world, lightRaySettings_t( ), limits, work, spot, trim ) ||
				 !FitProjectorAreaSides( areas, limits, work, spot, sides, &bsp, &world, NULL, -1, true ) ) {
				common->Warning( "jkxQ3Convert: fixture %d head %d native volume fitting failed", entity, j );
				success = false;
				break;
			}
			const idStr suffix	 = va( "/fixture_%d_%d", sourceLight->sourceEntity, j );
			const idStr fileBase = outputNamespace.Assets( "lights" ) + outputStem + suffix;
			const idStr material =
				outputNamespace.Assets( "lights" ) + outputNamespace.LightStem( outputStem ) + suffix;
			const idStr depthPath = fileBase + "_z.tga";
			const idStr xyPath	  = fileBase + "_xy.tga";
			if ( !ExportFixtureRamp( depthPath, *profile, spot, true, &meshes[ lenses[ j ].mesh ], &lenses[ j ],
									 maskPixels, maskWidth, maskHeight, maskPeak, limits, work ) ) {
				success = false;
				break;
			}
			owned.Append( depthPath );
			if ( !ExportFixtureRamp( xyPath, *profile, spot, false, &meshes[ lenses[ j ].mesh ], &lenses[ j ],
									 maskPixels, maskWidth, maskHeight, maskPeak, limits, work ) ) {
				success = false;
				break;
			}
			owned.Append( xyPath );
			materials.Append( material + "\n{\nzeroclamp\nlightFalloffImage " + material + "_z.tga\n{\nmap " +
							  material + "_xy.tga" + "\nzeroclamp\n" );
			for ( int channel = 0; channel < 3; ++channel ) {
				static const char *channels[] = { "red", "green", "blue" };
				materials.Append( va( "%s parm%d * ( 1 + %.9g * sinTable[ %.9g + time * %.9g ] )\n",
									  channels[ channel ], channel, double( profile->pulseFraction ),
									  double( profile->pulsePhase ), double( profile->pulseHz ) ) );
			}
			materials.Append( "}\n}\n" );
			replacement.text.Append(
				va( "{\n\"classname\" \"light\"\n\"name\" \"q3_light_%d%s\"\n\"q3_source_entity\" "
					"\"%d\"\n\"q3_model_fixture\" \"%d\"\n\"q3_fixture_head\" \"%d\"\n\"q3_light_style\" "
					"\"%d\"\n\"texture\" \"%s\"\n\"q3_light_protected\" \"1\"\n",
					sourceLight->sourceEntity, j == 0 ? "" : "_head1", sourceLight->sourceEntity, entity, j,
					sourceLight->style, material.c_str( ) ) );
			AppendFixtureVector( replacement.text, "origin", spot.origin );
			float color[ 3 ];
			for ( int k = 0; k < 3; ++k ) {
				color[ k ] = profile->color[ k ] * profile->intensity;
			}
			AppendFixtureVector( replacement.text, "_color", color );
			if ( !profile->shadows ) {
				replacement.text.Append( "\"noshadows\" \"1\"\n" );
			}
			AppendFixtureVector( replacement.text, "light_target", spot.target );
			AppendFixtureVector( replacement.text, "light_right", spot.right );
			AppendFixtureVector( replacement.text, "light_up", spot.up );
			AppendFixtureVector( replacement.text, "light_start", spot.start );
			AppendFixtureVector( replacement.text, "light_end", spot.end );
			if ( sourceLight->startOff ) {
				replacement.text.Append( "\"start_off\" \"1\"\n" );
			}
			replacement.text.Append( "}\n" );
			++heads;
		}
		if ( replacements.Num( ) != 0 ) {
			report.Append( "," );
		}
		report.Append( va( "\n{\"entity\":%d,\"sourceLight\":%d,\"heads\":2,\"sourceIntensity\":%.9g,"
						   "\"attenuationRange\":%.9g,\"planeResidual\":[%.9g,%.9g]",
						   entity, sourceLight->sourceEntity, double( sourceLight->intensity ), double( range ),
						   double( beams[ 0 ].planeResidual ), double( beams[ 1 ].planeResidual ) ) );
		report.Append( va( ",\"profile\":\"%s\",\"halfAngleDegrees\":%.9g,\"intensityPerHead\":%.9g,\"pulseHz\":%.9g,"
						   "\"pulseFraction\":%.9g,\"glowMaterial\":\"%s\"}",
						   profile->sourceModel, double( profile->halfAngleDegrees ), double( profile->intensity ),
						   double( profile->pulseHz ), double( profile->pulseFraction ), profile->glowMaterial ) );
		// Extend the profile report with the actual placement and immutable mask source.
		report.StripTrailing( '}' );
		report.Append( va( ",\"maskImage\":\"%s\",\"maskSha256\":\"%s\",\"emitterAdvance\":[%.9g,%.9g]}",
						   profile->maskImage, maskHash, double( lenses[ 0 ].emitterAdvance ),
						   double( lenses[ 1 ].emitterAdvance ) ) );
		replacements.Append( replacement );
	}
	if ( success && !AppendSurfaceFixtureLights( bsp, lights, assets, areas, outputStem, limits, work, replacements,
												 owned, materials, report, heads ) ) {
		common->Warning( "jkxQ3Convert: surface fixture refresh failed" );
		success = false;
	}
	idList<int>						 removedSources;
	const mapLightRemovalSettings_t *removalSettings = FindMapLightRemovals( outputNamespace.assets, inputStem );
	if ( success && removalSettings != NULL ) {
		if ( strcmp( removalSettings->sourceBspSha256, hash ) != 0 ) {
			common->Warning( "jkxQ3Convert: map light removal table does not match source BSP identity" );
			success = false;
		}
		for ( int i = 0; i < removalSettings->count && success; ++i ) {
			const mapLightRemoval_t &removal		 = removalSettings->lights[ i ];
			bool					 replacedFixture = false;
			for ( int j = 0; j < replacements.Num( ); ++j ) {
				replacedFixture |= replacements[ j ].fixtureEntity == removal.replacementFixture;
			}
			const entityString_t *classname = entities.Find( removal.sourceEntity, "classname" );
			const entityString_t *target	= entities.Find( removal.sourceEntity, "target" );
			if ( !replacedFixture || classname == NULL || target == NULL || !entities.Equal( *classname, "light" ) ||
				 !entities.Equal( *target, removal.expectedTarget ) ) {
				common->Warning( "jkxQ3Convert: map light removal %d failed source/replacement validation",
								 removal.sourceEntity );
				success = false;
				break;
			}
			removedSources.Append( removal.sourceEntity );
		}
	}
	int			  removedCount = 0;
	idFile_Memory map;
	const idStr	  materialFile = outputNamespace.Assets( "materials" ) + outputStem + "_fixtures.mtr";
	const idStr	  reportFile   = output + ".fixtures.json";
	if ( replacements.Num( ) == 0 ) {
		common->Warning( "jkxQ3Convert: fixture-refresh found no supported fixtures" );
		success = false;
	}
	if ( success ) {
		success = SpliceFixtureLights( original, replacements, removedSources, removedCount, map, limits ) &&
				  PublishGeneratedFile( materialFile, materials.c_str( ), materials.Length( ) );
		if ( success ) {
			owned.Append( materialFile );
		}
	}
	idStrList companions;
	report.Append(
		va( "\n],\"convertedSourceLights\":%d,\"projectorHeads\":%d,\"removedFromScene\":%d,\"mapLightRemovals\":[",
			replacements.Num( ), heads, removedCount ) );
	for ( int i = 0; i < removedSources.Num( ); ++i ) {
		const mapLightRemoval_t &removal = removalSettings->lights[ i ];
		report.Append( va( "%s{\"sourceEntity\":%d,\"replacementFixture\":%d,\"reason\":\"%s\"}", i == 0 ? "" : ",",
						   removal.sourceEntity, removal.replacementFixture, removal.reason ) );
	}
	report.Append( "]}\n" );
	if ( success ) {
		success = PublishGeneratedFile( reportFile, report.c_str( ), report.Length( ) );
		if ( success ) {
			owned.Append( reportFile );
		}
	}
	if ( success ) {
		success = CopyRefreshCompanions( input, output, companions ) &&
				  PublishGeneratedFile( output + ".map", map.GetDataPtr( ), map.Length( ) );
	}
	if ( !success ) {
		for ( int i = 0; i < owned.Num( ); ++i ) {
			fileSystem->RemoveFileChecked( owned[ i ] );
		}
		for ( int i = 0; i < companions.Num( ); ++i ) {
			fileSystem->RemoveFileChecked( companions[ i ] );
		}
		common->Warning( "jkxQ3Convert: fixture-refresh failed; no replacement scene published" );
		return;
	}
	common->Printf( "jkxQ3Convert: fixture-refresh converted %d source lights into %d fixture projectors in "
					"%s.map; removed %d listed map lights\n",
					replacements.Num( ), heads, output.c_str( ), removedCount );
}

static void RefreshRetainedLighting( const idCmdArgs &args, const bspView_t &bsp, const idList<unsigned char> &source,
									 bool grouped, bool bakeOnly, bool trimLights, bool trimStaticModels,
									 const char *triangleBase ) {
	const char *inputStem  = args.Argv( 3 );
	const char *outputStem = args.Argv( 4 );
	if ( !idGameDirPolicy::IsPortableSegment( inputStem ) || !idGameDirPolicy::IsPortableSegment( outputStem ) ||
		 strchr( inputStem, '.' ) != NULL || strchr( outputStem, '.' ) != NULL || strlen( inputStem ) > 100 ||
		 strlen( outputStem ) > 100 || idStr::Icmp( inputStem, outputStem ) == 0 ) {
		common->Warning( "jkxQ3Convert: light-refresh requires distinct portable map stems" );
		return;
	}
	mapSettings_t settings;
	settings.groupPoints	= grouped;
	settings.bakeOnlyPoints = bakeOnly;
	lightRaySettings_t trim;
	if ( trimLights ) {
		char *spacingEnd;
		char *depthEnd;
		trim.spacing		= strtod( args.Argv( 6 ), &spacingEnd );
		trim.referenceDepth = strtod( args.Argv( 7 ), &depthEnd );
		if ( *spacingEnd != '\0' || *depthEnd != '\0' || PointTrimSegments( trim ) == 0 ) {
			common->Warning( "jkxQ3Convert: light-refresh requires a positive trim grid of at most 51 segments" );
			return;
		}
		settings.pointTrim = &trim;
		settings.spotTrim  = &trim;
		if ( UsesDenseLightRays( &trim ) ) {
			settings.geometry.limits.maximumReferences = DENSE_LIGHT_TRACE_REFERENCE_LIMIT;
		}
	}
	const idStr inputBase  = outputNamespace.Map( inputStem );
	const idStr outputBase = outputNamespace.Map( outputStem );
	const idStr output	   = outputBase + ".map";
	const idStr pending	   = output + ".pending";
	if ( GridPathExists( output ) || GridPathExists( pending ) || !RefreshCompanionSlotsAvailable( outputBase ) ) {
		common->Warning( "jkxQ3Convert: light-refresh output already exists: %s", output.c_str( ) );
		return;
	}
	char hash[ 65 ];
	HashSourceBytes( source, hash );
	const idStr header = va( "{\n\"version\":1,\n\"stringEncoding\":\"source-bytes-as-U+0000-U+00FF\",\n"
							 "\"sourceBspSha256\":\"%s\",",
							 hash );
	{
		idFileLocal provenance( fileSystem->OpenFileRead( inputBase + ".entities.json", false ) );
		char		prefix[ 256 ];
		if ( static_cast<idFile *>( provenance ) == NULL ||
			 provenance->Read( prefix, header.Length( ) ) != header.Length( ) ||
			 memcmp( prefix, header.c_str( ), header.Length( ) ) != 0 ) {
			common->Warning( "jkxQ3Convert: light-refresh BSP does not match map provenance" );
			return;
		}
	}
	entityView_t	   entities;
	retainedLightSet_t lights;
	if ( !entities.Open( bsp ) || !lights.Open( entities, source.Num( ) ) || lights.Count( ) == 0 ) {
		common->Warning( "jkxQ3Convert: light-refresh requires a valid retained BSP light set" );
		return;
	}
	settings.retainedLights = &lights;
	settings.geometry.limits.memoryLimit -= source.Num( );
	const idStr prefix			= outputNamespace.Assets( "lights" ) + inputStem;
	settings.surfaceLightPrefix = prefix.c_str( );
	if ( ( grouped && ( declManager->FindMaterial( prefix + "/sublight_fit", false ) == NULL ||
						declManager->FindMaterial( prefix + "/spot/sublight_fit", false ) == NULL ) ) ||
		 ( bakeOnly && declManager->FindMaterial( prefix + "/bake_point", false ) == NULL ) ) {
		common->Warning( "jkxQ3Convert: light-refresh requires the source scene's generated light-role materials" );
		return;
	}
	idList<char> original;
	{
		idFileLocal input( fileSystem->OpenFileRead( inputBase + ".map", false ) );
		const int	length = static_cast<idFile *>( input ) != NULL ? input->Length( ) : 0;
		if ( length <= 0 || length > 64 * 1024 * 1024 ||
			 uint64_t( length ) > settings.geometry.limits.memoryLimit / 3 ) {
			common->Warning( "jkxQ3Convert: light-refresh input map is missing or exceeds its memory budget" );
			return;
		}
		original.SetNum( length );
		if ( input->Read( original.Ptr( ), length ) != length ) {
			common->Warning( "jkxQ3Convert: light-refresh input map read failed" );
			return;
		}
	}
	worldTriangleTrace_t staticTrace;
	if ( trimStaticModels || triangleBase != NULL ) {
		// Charge the input bytes retained during the splice as well.
		const uint64_t retained = uint64_t( original.NumAllocated( ) ) + entities.MemoryBytes( );
		if ( retained >= settings.geometry.limits.memoryLimit ) {
			return;
		}
		settings.geometry.limits.memoryLimit -= size_t( retained );
		if ( !BuildRetainedLightTrace( inputBase, bsp, settings, trimStaticModels, triangleBase, staticTrace ) ) {
			common->Warning( "jkxQ3Convert: light-refresh could not build the requested triangle occlusion" );
			return;
		}
	}
	idFile_Memory replacement;
	mapReport_t	  report;
	if ( !WriteRetainedMapLights( bsp, replacement, settings, report ) ) {
		common->Warning( "jkxQ3Convert: light-refresh could not regenerate retained lights (%d, source light %d, "
						 "work %llu/%llu)",
						 int( report.error ), report.failedLightEntity,
						 static_cast<unsigned long long>( report.references ),
						 static_cast<unsigned long long>( settings.geometry.limits.maximumReferences ) );
		return;
	}
	bool success;
	{
		idFileLocal candidate( fileSystem->OpenFileWrite( pending ) );
		success = static_cast<idFile *>( candidate ) != NULL &&
				  SpliceRetainedMapLights( original.Ptr( ), original.Num( ), replacement.GetDataPtr( ),
										   replacement.Length( ), *candidate, settings, report ) &&
				  candidate->Sync( );
	}
	idList<idStr> companions;
	if ( !success || !CopyRefreshCompanions( inputBase, outputBase, companions ) ||
		 !fileSystem->PromoteFile( pending, output ) ) {
		fileSystem->RemoveFileChecked( pending );
		for ( int i = 0; i < companions.Num( ); ++i ) {
			fileSystem->RemoveFileChecked( companions[ i ] );
		}
		if ( report.error == MAP_LIGHT_ROLE_CONFLICT ) {
			common->Warning(
				"jkxQ3Convert: light-refresh needs group-points and/or bake-only-points to retain source roles" );
			return;
		}
		common->Warning( "jkxQ3Convert: light-refresh rejected the map or could not publish output (%d)",
						 int( report.error ) );
		return;
	}
	common->Printf( "jkxQ3Convert: refreshed %d retained lights in %s\n", report.retainedLights, output.c_str( ) );
}

static void RefreshSurfaceLighting( const idCmdArgs &args, const bspView_t &bsp, const idList<unsigned char> &source,
									bool trimDepth, bool trimAreas, bool trimTriangles, bool trimStaticModels,
									bool refreshMovers ) {
	const char *inputStem  = args.Argv( 3 );
	const char *outputStem = args.Argv( 4 );
	if ( !idGameDirPolicy::IsPortableSegment( inputStem ) || !idGameDirPolicy::IsPortableSegment( outputStem ) ||
		 strchr( inputStem, '.' ) != NULL || strchr( outputStem, '.' ) != NULL || strlen( inputStem ) > 100 ||
		 strlen( outputStem ) > 100 || idStr::Icmp( inputStem, outputStem ) == 0 ) {
		common->Warning( "jkxQ3Convert: surface-refresh requires distinct portable map stems" );
		return;
	}
	lightRaySettings_t trim;
	if ( trimDepth ) {
		char *spacingEnd;
		char *depthEnd;
		trim.spacing		= strtod( args.Argv( 7 ), &spacingEnd );
		trim.referenceDepth = strtod( args.Argv( 8 ), &depthEnd );
		if ( *spacingEnd != '\0' || *depthEnd != '\0' || PointTrimSegments( trim ) == 0 ) {
			common->Warning( "jkxQ3Convert: surface-refresh requires a positive trim grid of at most 51 segments" );
			return;
		}
	}
	const idStr inputBase  = outputNamespace.Map( inputStem );
	const idStr outputBase = outputNamespace.Map( outputStem );
	const idStr material   = outputNamespace.Assets( "materials" ) + outputStem + "_surface_lights.mtr";
	if ( GridPathExists( outputBase + ".map" ) || GridPathExists( outputBase + ".map.pending" ) ||
		 GridPathExists( outputBase + ".proc" ) || GridPathExists( outputBase + ".mapc" ) ||
		 GridPathExists( material ) || GridPathExists( material + ".pending" ) ||
		 !RefreshCompanionSlotsAvailable( outputBase ) ) {
		common->Warning( "jkxQ3Convert: surface-refresh requires a fresh output namespace" );
		return;
	}
	char hash[ 65 ];
	HashSourceBytes( source, hash );
	const idStr header = va( "{\n\"version\":1,\n\"stringEncoding\":\"source-bytes-as-U+0000-U+00FF\",\n"
							 "\"sourceBspSha256\":\"%s\",",
							 hash );
	{
		idFileLocal provenance( fileSystem->OpenFileRead( inputBase + ".entities.json", false ) );
		char		prefix[ 256 ];
		if ( static_cast<idFile *>( provenance ) == NULL ||
			 provenance->Read( prefix, header.Length( ) ) != header.Length( ) ||
			 memcmp( prefix, header.c_str( ), header.Length( ) ) != 0 ) {
			common->Warning( "jkxQ3Convert: surface-refresh BSP does not match map provenance" );
			return;
		}
	}
	idList<char> original;
	{
		idFileLocal input( fileSystem->OpenFileRead( inputBase + ".map", false ) );
		const int	length = static_cast<idFile *>( input ) != NULL ? input->Length( ) : 0;
		if ( length <= 0 || length > 64 * 1024 * 1024 ||
			 uint64_t( length ) * 3 + source.Num( ) >= bspSettings_t( ).memoryLimit ) {
			common->Warning( "jkxQ3Convert: surface-refresh input map is missing or exceeds its memory budget" );
			return;
		}
		original.SetNum( length );
		if ( input->Read( original.Ptr( ), length ) != length ) {
			common->Warning( "jkxQ3Convert: surface-refresh input map read failed" );
			return;
		}
	}
	const bool kejimPost = strcmp( hash, "7758dd300182c96fc99bba3aa65ef2fba48daacf77d10a66af3c98429725fa48" ) == 0;
	idStr	 proc;
	uint32_t crc = 0;
	bool	 inlineWorld = false;
	idMapFile  native;
	if ( refreshMovers && !kejimPost ) {
		common->Warning( "jkxQ3Convert: refresh-movers has no verified adapter for this BSP" );
		return;
	}
	const uint64_t nativeBytes = trimAreas || refreshMovers ? uint64_t( original.Num( ) ) * 3 : 0;
	if ( uint64_t( source.Num( ) ) + uint64_t( original.NumAllocated( ) ) + nativeBytes >=
		 bspSettings_t( ).memoryLimit ) {
		common->Warning( "jkxQ3Convert: surface-refresh native map exceeds its memory budget" );
		return;
	}
	if ( ( trimAreas || refreshMovers ) && ( GridPathExists( inputBase + ".map" + Lexer::sCompiledFileSuffix ) ||
											 !native.Parse( inputBase.c_str( ), true, false, false ) ) ) {
		common->Warning( "jkxQ3Convert: surface-refresh requires the original text MAP" );
		return;
	}
	mapScriptRunner_t		 ramp		 = { };
	const mapScriptRunner_t *refreshRamp = NULL;
	if ( refreshMovers ) {
		if ( native.FindEntity( "q3_mover_296" ) == NULL ) {
			common->Warning( "jkxQ3Convert: refresh-movers requires the existing native exit ramp" );
			return;
		}
		entityView_t entities;
		char		 modelName[ 16 ];
		bool		 hasOrigin;
		if ( !entities.Open( bsp ) || !RunnerText( entities, 296, "model", modelName, sizeof( modelName ) ) ||
			 strcmp( modelName, "*125" ) != 0 ||
			 !RunnerText( entities, 296, "script_targetname", ramp.scriptTargetName,
						  sizeof( ramp.scriptTargetName ) ) ||
			 strcmp( ramp.scriptTargetName, "exit_ramp" ) != 0 ||
			 !entities.Vector( 296, "origin", ramp.origin, hasOrigin ) || !hasOrigin ) {
			common->Warning( "jkxQ3Convert: surface-refresh cannot verify the source exit ramp" );
			return;
		}
		ramp.sourceEntity  = 296;
		ramp.usableModel   = 125;
		ramp.scriptedMover = true;
		refreshRamp		   = &ramp;
	}
	if ( trimAreas ) {
		proc			= inputBase + ".proc";
		idStr alternate = inputBase;
		alternate.SetFileExtension( MD5R_PROC_FILE_EXT );
		if ( GridPathExists( alternate ) || GridPathExists( alternate + Lexer::sCompiledFileSuffix ) ||
			 GridPathExists( proc + Lexer::sCompiledFileSuffix ) ) {
			common->Warning( "jkxQ3Convert: surface-refresh requires the original text MAP and classic PROC" );
			return;
		}
		if ( trimStaticModels && ( GridPathExists( inputBase + ".ent" ) || GridPathExists( inputBase + ".entx" ) ) ) {
			common->Warning( "jkxQ3Convert: static model trimming requires a MAP without entity overrides" );
			return;
		}
		crc = native.GetGeometryCRC( );
		inlineWorld = MapInlinesSourceWorld( native );
	}
	ExportLitScene( bsp, source.Ptr( ), 0, outputStem, args.Argv( 5 ), NULL, trimDepth ? &trim : NULL, true, false,
					false, trimAreas ? proc.c_str( ) : NULL, crc, inlineWorld, false, NULL, trimTriangles, &original,
					kejimPost, inputBase.c_str( ), trimStaticModels ? &native : NULL, nativeBytes, refreshRamp, NULL,
					false, args.Argv( 2 ) );
}

static const char *const playerBryarRequired[] = {
	"def/default_imperial.def",
	"models/jk2/bryar_world.md5mesh",
	"sound/jk2/weapons/bryar/fire.wav",
	"def/bryar_view.def",
	"models/jk2/bryar_view.md5mesh",
	"models/jk2/bryar_view_idle.md5anim",
	"models/jk2/bryar_view_fire.md5anim",
	"models/jk2/bryar_view_putaway.md5anim",
	"models/jk2/bryar_view_raise.md5anim",
};

static const char *const playerBryarSamples[] = {
	"sound/jk2/weapons/bryar/alt_fire.wav",
	"sound/jk2/weapons/bryar/altcharge.wav",
};

static const char *const playerBryarOutputs[] = {
	"textures/jk2/bryar_front.jpg",
	"textures/jk2/bryar_side.jpg",
	"textures/jk2/bryar_blob.tga",
	"textures/jk2/bryar_icon.tga",
	"textures/jk2/bryar_glow.jpg",
	"sound/player_bryar.sndshd",
	"materials/jk2/player_bryar.mtr",
	"effects/jk2/bryar_flash.fx",
	"effects/jk2/bryar_altflash.fx",
	"effects/jk2/bryar_impact.fx",
	"def/player_bryar.def",
};
