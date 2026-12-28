// Copyright (C) 2026 JKX
static bool ReadSceneFogParameters( const shaderLibrary_t &library, const char *name, uint64_t &remainingWork,
									float color[ 3 ], float &depth ) {
	const libraryDefinition_t *definition = library.Definition( library.Find( name ) );
	if ( definition == NULL ) {
		return false;
	}
	const libraryFile_t	 *file	 = library.File( definition->file );
	const shaderRecord_t *record = file != NULL ? file->view.Shader( definition->shader ) : NULL;
	if ( record == NULL || uint64_t( record->directiveCount ) > remainingWork ) {
		return false;
	}
	remainingWork -= uint64_t( record->directiveCount );
	int fogDirective = -1;
	for ( int i = 0; i < record->directiveCount; ++i ) {
		const int				 index	   = record->firstDirective + i;
		const shaderDirective_t *directive = file->view.Directive( index );
		if ( directive->stage != -1 || !file->view.Equal( directive->firstToken, "fogparms" ) ) {
			continue;
		}
		if ( fogDirective != -1 ) {
			return false;
		}
		fogDirective = index;
	}
	return DecodeShaderFogParameters( file->view, fogDirective, color, depth ) && depth > 1;
}

static bool PrepareFogs( const bspView_t &bsp, const bspModel_t &model, const shaderLibrary_t &library,
						 uint64_t &remainingWork, idList<mapFog_t> &fogs ) {
	const int count = bsp.RecordCount( LUMP_FOGS );
	for ( int i = 0; i < count; ++i ) {
		bspFog_t source;
		if ( remainingWork == 0 || !bsp.ReadFog( i, source ) ) {
			return false;
		}
		--remainingWork;
		const bool global = source.brush == -1;
		if ( !global && ( source.brush < model.firstBrush || source.brush - model.firstBrush >= model.brushCount ) ) {
			continue;
		}
		fogVolume_t volume;
		if ( fogs.Num( ) >= 1024 || !DecodeFogVolume( bsp, i, volume ) ) {
			common->Warning( "jkxQ3Convert: fog %d has unsupported bounds", i );
			return false;
		}
		int	  zAxis = 2;
		float sign	= 1;
		if ( volume.hasEntryPlane ) {
			zAxis = -1;
			for ( int axis = 0; axis < 3; ++axis ) {
				const float normal = volume.entryPlane.normal[ axis ];
				if ( normal == 0 ) {
					continue;
				}
				if ( zAxis != -1 || ( normal != -1 && normal != 1 ) ) {
					common->Warning( "jkxQ3Convert: fog %d has a non-axial entry plane", i );
					return false;
				}
				zAxis = axis;
				sign  = normal;
			}
			if ( zAxis == -1 || sign * volume.bounds[ sign > 0 ? 1 : 0 ][ zAxis ] != volume.entryPlane.distance ) {
				common->Warning( "jkxQ3Convert: fog %d entry plane is not on its bounding box", i );
				return false;
			}
		} else {
			common->Printf( "jkxQ3Convert: fog %d shader '%s' uses a native box approximation (%s)\n", i, source.shader,
							global ? "global fog bounded by the selected model" : "no authored entry plane" );
		}
		mapFog_t fog = { };
		if ( !ReadSceneFogParameters( library, source.shader, remainingWork, fog.color, fog.depth ) ) {
			common->Warning( "jkxQ3Convert: fog %d shader '%s' needs valid fog parameters and depth above 1", i,
							 source.shader );
			return false;
		}
		fog.sourceFog		= i;
		fog.global			= global;
		const int axes[ 3 ] = { ( zAxis + 1 ) % 3, ( zAxis + 2 ) % 3, zAxis };
		for ( int axis = 0; axis < 3; ++axis ) {
			const int	 world	= axes[ axis ];
			const double low	= global ? model.minimum[ world ] : volume.bounds[ 0 ][ world ];
			const double high	= global ? model.maximum[ world ] : volume.bounds[ 1 ][ world ];
			fog.origin[ world ] = float( ( low + high ) * .5 );
			fog.radius[ axis ]	= float( ( high - low ) * .5 );
			if ( fog.radius[ axis ] <= 0 || !bspView_t::FloatIsFinite( fog.radius[ axis ] ) ) {
				return false;
			}
			fog.rotation[ axis * 3 + world ] = axis == 0 ? 1 : sign;
		}
		fogs.Append( fog );
	}
	return true;
}

static const int MAX_SCENE_SUNS = 64;
static const int MAX_SCENE_SKY_FILLS = 64;

static bool CollectSunLights( const shaderView_t &source, int shader, const bspModel_t &world, const char *name,
							  uint64_t &remainingWork, idList<sunLight_t> &suns ) {
	const shaderRecord_t *record = source.Shader( shader );
	for ( int i = 0; i < record->directiveCount; ++i ) {
		if ( remainingWork == 0 ) {
			common->Warning( "jkxQ3Convert: sun directive work budget exhausted" );
			return false;
		}
		--remainingWork;
		const int				   index = record->firstDirective + i;
		const shaderLightingKind_t kind	 = source.LightingKind( index );
		if ( kind == SHADER_LIGHT_SUN_EXT ) {
			common->Warning( "jkxQ3Convert: unsupported q3map_sunExt in '%s'", name );
		}
		if ( kind != SHADER_LIGHT_SUN ) {
			continue;
		}
		sunLight_t sun;
		if ( !DecodeSunLight( source, index, world, sun ) ) {
			common->Warning( "jkxQ3Convert: invalid q3map_sun in '%s', line %d", name,
							 source.Token( source.Directive( index )->firstToken )->line );
			return false;
		}
		if ( uint64_t( suns.Num( ) ) > remainingWork ) {
			common->Warning( "jkxQ3Convert: sun deduplication work budget exhausted" );
			return false;
		}
		remainingWork -= uint64_t( suns.Num( ) );
		bool duplicate = false;
		for ( int candidate = 0; candidate < suns.Num( ); ++candidate ) {
			const sunLight_t &existing = suns[ candidate ];
			if ( memcmp( sun.color, existing.color, sizeof( sun.color ) ) == 0 &&
				 memcmp( sun.direction, existing.direction, sizeof( sun.direction ) ) == 0 ) {
				duplicate = true;
				break;
			}
		}
		if ( !duplicate ) {
			if ( suns.Num( ) >= MAX_SCENE_SUNS ) {
				common->Warning( "jkxQ3Convert: unique sun count exceeds %d", MAX_SCENE_SUNS );
				return false;
			}
			suns.Append( sun );
		}
	}
	return true;
}

static const int MAX_SURFACE_LIGHTS = 8192;

struct surfaceEmission_t {
	float  intensity = 0;
	idVec3 color	 = idVec3( 1, 1, 1 );
	bool   supplementalGlow = false;
	int	   detail			= 1;
};

static bool ReadSurfaceEmission( assetSet_t &assets, const shaderView_t &shader, int index, const char *name,
								 const materialSettings_t &settings, uint64_t &work, uint64_t &imageWork,
								 surfaceEmission_t &emission ) {
	const int directive = shader.FindDirective( index, -1, "q3map_surfacelight" );
	if ( directive < 0 ) {
		return true;
	}
	const shaderDirective_t *line = shader.Directive( directive );
	if ( line->tokenCount != 2 || !shader.Number( line->firstToken + 1, emission.intensity ) ||
		 emission.intensity < 0 ) {
		return false;
	}
	char	  image[ 512 ];
	const int lightImage = shader.FindDirective( index, -1, "q3map_lightimage" );
	if ( lightImage >= 0 ) {
		const shaderDirective_t *imageLine = shader.Directive( lightImage );
		if ( imageLine->tokenCount != 2 || !shader.CopyToken( imageLine->firstToken + 1, image, sizeof( image ) ) ) {
			return false;
		}
	} else {
		idStr::Copynz( image, name, sizeof( image ) );
		const shaderRecord_t *record = shader.Shader( index );
		for ( int i = 0; i < record->directiveCount; ++i ) {
			if ( work == 0 ) {
				return false;
			}
			--work;
			const shaderDirective_t *stage = shader.Directive( record->firstDirective + i );
			if ( stage->stage >= 0 && stage->tokenCount >= 2 &&
				 ( shader.Equal( stage->firstToken, "map" ) || shader.Equal( stage->firstToken, "clampmap" ) ) &&
				 !shader.Equal( stage->firstToken + 1, "$lightmap" ) ) {
				if ( !shader.CopyToken( stage->firstToken + 1, image, sizeof( image ) ) ) {
					return false;
				}
				break;
			}
		}
	}
	if ( emission.intensity == 0 || idStr::Icmp( image, "$identitylight" ) == 0 ) {
		return true;
	}
	assetReference_t reference;
	if ( !assets.Image( image, reference ) ) {
		const int				 editorImage = shader.FindDirective( index, -1, "qer_editorimage" );
		const shaderDirective_t *editor		 = editorImage >= 0 ? shader.Directive( editorImage ) : NULL;
		char					 fallback[ 512 ];
		if ( editor && ( editor->tokenCount != 2 ||
						 !shader.CopyToken( editor->firstToken + 1, fallback, sizeof( fallback ) ) ) ) {
			return false;
		}
		// q3map2 uses shaderImage when lightImage cannot be loaded. Academy
		// includes shaders where even the editor image is absent. Its compiler
		// default is white, so retain the authored surface intensity.
		if ( !editor || !assets.Image( fallback, reference ) ) {
			if ( !outputNamespace.academy ) {
				common->Warning( "jkxQ3Convert: missing surface emission image '%s'", image );
				return false;
			}
			if ( !assets.Image( name, reference ) ) {
				common->Warning( "jkxQ3Convert: missing emission image '%s' for '%s', using q3map2 white", image, name );
				return true;
			}
			idStr::Copynz( fallback, name, sizeof( fallback ) );
		}
		common->Warning( "jkxQ3Convert: missing emission image '%s' for '%s', using shader image '%s'", image,
						 name, reference.name );
		idStr::Copynz( image, fallback, sizeof( image ) );
	}
	if ( reference.builtin ) {
		return true;
	}
	idList<unsigned char> encoded;
	idList<byte>		  pixels;
	int					  width	 = 0;
	int					  height = 0;
	uint64_t			  peak	 = 0;
	if ( !ReadSourcePixels( assets, reference, settings.limits.memoryLimit, encoded, pixels, width, height, work, peak,
							imageWork, settings ) ) {
		return false;
	}
	const int count = pixels.Num( ) / 4;
	if ( count == 0 || uint64_t( count ) > imageWork ) {
		return false;
	}
	imageWork -= uint64_t( count );
	uint64_t sum[ 3 ] = { };
	for ( int i = 0; i < count; ++i ) {
		if ( ( i & 1023 ) == 0 && settings.limits.cancelled != NULL &&
			 settings.limits.cancelled( settings.limits.context ) ) {
			return false;
		}
		for ( int channel = 0; channel < 3; ++channel ) {
			sum[ channel ] += pixels[ i * 4 + channel ];
		}
	}
	for ( int channel = 0; channel < 3; ++channel ) {
		emission.color[ channel ] = float( double( sum[ channel ] ) / ( 255.0 * count ) );
	}
	return true;
}

static void FitSurfaceLightFootprint( const surfaceMesh_t &mesh, mapSurfaceLight_t &light ) {
	// Texture coordinates may be aligned to the world even on a rotated panel.
	// Fit the smallest enclosing rectangle from the authored triangle edges.
	// Keep the existing projected bounds for curved or densely tessellated faces.
	const idVec3 origin( light.origin[ 0 ], light.origin[ 1 ], light.origin[ 2 ] );
	const idVec3 normal( light.projector.direction[ 0 ], light.projector.direction[ 1 ],
						 light.projector.direction[ 2 ] );
	idVec3		 bestCenter = origin;
	idVec3		 bestRight( light.projector.right[ 0 ], light.projector.right[ 1 ], light.projector.right[ 2 ] );
	idVec3		 bestUp( light.projector.up[ 0 ], light.projector.up[ 1 ], light.projector.up[ 2 ] );
	float		 bestArea = bestRight.Length( ) * bestUp.Length( );
	if ( mesh.source.type == MST_PLANAR && mesh.indices.Num( ) <= 96 ) {
		for ( int i = 0; i < mesh.indices.Num( ); ++i ) {
			const meshVertex_t &a = mesh.vertices[ mesh.indices[ i ] ];
			const meshVertex_t &b = mesh.vertices[ mesh.indices[ i - i % 3 + ( i + 1 ) % 3 ] ];
			idVec3				right( b.xyz[ 0 ] - a.xyz[ 0 ], b.xyz[ 1 ] - a.xyz[ 1 ], b.xyz[ 2 ] - a.xyz[ 2 ] );
			right -= normal * ( right * normal );
			if ( right.Normalize( ) < 0.01f ) {
				continue;
			}
			const idVec3 up = right.Cross( normal );
			idBounds	 bounds;
			bounds.Clear( );
			for ( int j = 0; j < mesh.indices.Num( ); ++j ) {
				const meshVertex_t &vertex = mesh.vertices[ mesh.indices[ j ] ];
				const idVec3		delta  = idVec3( vertex.xyz[ 0 ], vertex.xyz[ 1 ], vertex.xyz[ 2 ] ) - origin;
				bounds.AddPoint( idVec3( delta * right, delta * up, 0 ) );
			}
			const idVec3 halfSize = ( bounds[ 1 ] - bounds[ 0 ] ) * 0.5f;
			const float	 area	  = ( halfSize.x + 0.01f ) * ( halfSize.y + 0.01f );
			if ( area >= bestArea || halfSize.x < 0.5f || halfSize.y < 0.5f ) {
				continue;
			}
			bestArea			= area;
			const idVec3 center = bounds.GetCenter( );
			bestCenter			= origin + right * center.x + up * center.y;
			bestRight			= right * ( halfSize.x + 0.01f );
			bestUp				= up * ( halfSize.y + 0.01f );
		}
	}
	for ( int axis = 0; axis < 3; ++axis ) {
		light.projector.origin[ axis ] += bestCenter[ axis ] - origin[ axis ];
		light.origin[ axis ]		  = bestCenter[ axis ];
		light.projector.right[ axis ] = bestRight[ axis ];
		light.projector.up[ axis ]	  = bestUp[ axis ];
		light.flareCenter[ axis ] = bestCenter[ axis ];
		light.flareRight[ axis ]  = bestRight[ axis ];
		light.flareUp[ axis ]	  = bestUp[ axis ];
	}
}

static bool FindFixtureRecess( const bspView_t &bsp, const bspModel_t &model, const surfaceMesh_t &mesh,
							   const bspSettings_t &limits, uint64_t &work, mapSurfaceLight_t &light ) {
	const fixtureFlareSettings_t &fixture = *light.fixtureFlare;
	light.flareOffset					  = fixture.clearance + fixture.fallbackRecess;
	if ( !fixture.deriveRecess || mesh.source.type != MST_PLANAR || mesh.vertices.Num( ) > 96 ) {
		return true;
	}
	const idVec3 normal( light.projector.direction[ 0 ], light.projector.direction[ 1 ],
						 light.projector.direction[ 2 ] );
	const idVec3 origin( light.flareCenter[ 0 ], light.flareCenter[ 1 ], light.flareCenter[ 2 ] );
	idVec3		 right( light.flareRight[ 0 ], light.flareRight[ 1 ], light.flareRight[ 2 ] );
	idVec3		 up( light.flareUp[ 0 ], light.flareUp[ 1 ], light.flareUp[ 2 ] );
	const float	 halfWidth							 = right.Normalize( ) - 0.01f;
	const float	 halfHeight							 = up.Normalize( ) - 0.01f;
	const float	 edgeTolerance						 = 0.125f;
	const int	 maxDepth							 = 16;
	const int	 depthSteps							 = 8;
	float		 scores[ maxDepth * depthSteps + 1 ] = { };
	float		 depths[ maxDepth * depthSteps + 1 ] = { };
	for ( int i = 0; i < model.surfaceCount; ++i ) {
		if ( work == 0 || ( ( i & 255 ) == 0 && limits.cancelled != NULL && limits.cancelled( limits.context ) ) ) {
			return false;
		}
		--work;
		bspSurface_t surface;
		if ( !bsp.ReadSurface( model.firstSurface + i, surface ) ) {
			return false;
		}
		if ( surface.shader == mesh.source.shader || surface.type != MST_PLANAR || surface.vertexCount < 3 ) {
			continue;
		}
		bspVertex_t first;
		if ( !bsp.ReadVertex( surface.firstVertex, first ) ) {
			return false;
		}
		const idVec3 facing( first.normal[ 0 ], first.normal[ 1 ], first.normal[ 2 ] );
		const idVec3 start = idVec3( first.xyz[ 0 ], first.xyz[ 1 ], first.xyz[ 2 ] ) - origin;
		const float	 depth = start * normal;
		if ( facing * normal < 0.999f || depth <= edgeTolerance || depth > maxDepth + 0.05f ) {
			continue;
		}
		bspShader_t shader;
		if ( !bsp.ReadShader( surface.shader, shader ) ) {
			return false;
		}
		if ( ( shader.surfaceFlags & ( raven::SURF_NODRAW | raven::SURF_SKY ) ) != 0 ||
			 ( shader.contents & raven::CONTENTS_TRANSLUCENT ) != 0 ) {
			continue;
		}
		if ( uint64_t( surface.vertexCount ) > work ) {
			return false;
		}
		work -= surface.vertexCount;
		const int bin  = Min( maxDepth * depthSteps, int( depth * depthSteps + 0.5f ) );
		idVec3	  prev = start;
		for ( int j = 1; j <= surface.vertexCount; ++j ) {
			bspVertex_t vertex;
			if ( !bsp.ReadVertex( surface.firstVertex + j % surface.vertexCount, vertex ) ) {
				return false;
			}
			const idVec3 next = idVec3( vertex.xyz[ 0 ], vertex.xyz[ 1 ], vertex.xyz[ 2 ] ) - origin;
			const float	 r0	  = prev * right;
			const float	 r1	  = next * right;
			const float	 u0	  = prev * up;
			const float	 u1	  = next * up;
			float		 span = 0.0f;
			if ( fabsf( fabsf( r0 ) - halfWidth ) <= edgeTolerance && fabsf( r1 - r0 ) <= edgeTolerance ) {
				span = Min( Max( u0, u1 ), halfHeight ) - Max( Min( u0, u1 ), -halfHeight );
			} else if ( fabsf( fabsf( u0 ) - halfHeight ) <= edgeTolerance && fabsf( u1 - u0 ) <= edgeTolerance ) {
				span = Min( Max( r0, r1 ), halfWidth ) - Max( Min( r0, r1 ), -halfWidth );
			}
			if ( span >= 4.0f && fabsf( next * normal - depth ) <= edgeTolerance &&
				 fabsf( prev * normal - depth ) <= edgeTolerance ) {
				scores[ bin ] += span;
				depths[ bin ] = Max( depths[ bin ], depth );
			}
			prev = next;
		}
	}
	int	  best	   = 0;
	float runnerUp = 0.0f;
	for ( int i = 1; i <= maxDepth * depthSteps; ++i ) {
		if ( scores[ i ] > scores[ best ] ) {
			runnerUp = scores[ best ];
			best	 = i;
		} else {
			runnerUp = Max( runnerUp, scores[ i ] );
		}
	}
	if ( scores[ best ] >= 2.0f * Min( halfWidth, halfHeight ) && runnerUp < 0.8f * scores[ best ] ) {
		light.flareOffset = fixture.clearance + depths[ best ];
	}
	return true;
}

static bool BuildSurfaceLight( const surfaceMesh_t &mesh, const surfaceEmission_t &emission,
							   mapSurfaceLight_t &light ) {
	idVec3 weightedOrigin( 0, 0, 0 );
	idVec3 weightedNormal( 0, 0, 0 );
	idVec3 largestNormal( 0, 0, 0 );
	idVec3 tangent( 0, 0, 0 );
	float  area	   = 0;
	float  largest = 0;
	for ( int i = 0; i < mesh.indices.Num( ); i += 3 ) {
		const meshVertex_t &a = mesh.vertices[ mesh.indices[ i ] ];
		const meshVertex_t &b = mesh.vertices[ mesh.indices[ i + 1 ] ];
		const meshVertex_t &c = mesh.vertices[ mesh.indices[ i + 2 ] ];
		const idVec3		origin( a.xyz[ 0 ], a.xyz[ 1 ], a.xyz[ 2 ] );
		const idVec3		ab			 = idVec3( b.xyz[ 0 ], b.xyz[ 1 ], b.xyz[ 2 ] ) - origin;
		const idVec3		ac			 = idVec3( c.xyz[ 0 ], c.xyz[ 1 ], c.xyz[ 2 ] ) - origin;
		idVec3				normal		 = ac.Cross( ab );
		const float			triangleArea = normal.Normalize( ) * 0.5f;
		if ( triangleArea <= 0.000001f ) {
			continue;
		}
		const idVec3 authored( a.normal[ 0 ] + b.normal[ 0 ] + c.normal[ 0 ],
							   a.normal[ 1 ] + b.normal[ 1 ] + c.normal[ 1 ],
							   a.normal[ 2 ] + b.normal[ 2 ] + c.normal[ 2 ] );
		if ( normal * authored < 0 ) {
			normal = -normal;
		}
		area += triangleArea;
		weightedOrigin += ( origin + ( ab + ac ) / 3.0f ) * triangleArea;
		weightedNormal += normal * triangleArea;
		if ( triangleArea > largest ) {
			largest		   = triangleArea;
			largestNormal  = normal;
			const float t1 = b.st[ 1 ] - a.st[ 1 ];
			const float t2 = c.st[ 1 ] - a.st[ 1 ];
			tangent		   = ab * t2 - ac * t1;
		}
	}
	if ( !( area > 0 ) || !bspView_t::FloatIsFinite( area ) ) {
		return false;
	}
	const idVec3 center = weightedOrigin / area;
	if ( weightedNormal.Normalize( ) < area * 0.01f ) {
		weightedNormal = largestNormal;
	}
	tangent -= weightedNormal * ( tangent * weightedNormal );
	if ( tangent.Normalize( ) < 0.00001f ) {
		const idVec3 reference = fabsf( weightedNormal.z ) > 0.99f ? idVec3( 0, 1, 0 ) : idVec3( 0, 0, 1 );
		tangent				   = weightedNormal.Cross( reference );
		tangent.Normalize( );
	}
	const idVec3 up			   = tangent.Cross( weightedNormal );
	float		 halfWidth	   = 0.5f;
	float		 halfHeight	   = 0.5f;
	float		 forwardExtent = 0;
	for ( int i = 0; i < mesh.indices.Num( ); ++i ) {
		const meshVertex_t &vertex = mesh.vertices[ mesh.indices[ i ] ];
		const idVec3		offset = idVec3( vertex.xyz[ 0 ], vertex.xyz[ 1 ], vertex.xyz[ 2 ] ) - center;
		halfWidth				   = fmaxf( halfWidth, fabsf( tangent * offset ) + 0.01f );
		halfHeight				   = fmaxf( halfHeight, fabsf( up * offset ) + 0.01f );
		forwardExtent			   = fmaxf( forwardExtent, weightedNormal * offset );
	}
	const float range =
		float( fmin( 4096, fmax( 64, sqrt( double( emission.intensity ) * area / 3.141592653589793 ) ) ) );
	const float start = forwardExtent + 1;
	if ( !( start < range ) ) {
		return false;
	}
	light.sourceSurface			= mesh.sourceSurface;
	light.emittingArea			= area;
	light.apexOffset			= range;
	light.projector.nearDepth	= range + start;
	light.projector.targetDepth = range + start;
	light.projector.farDepth	= range * 2;
	for ( int axis = 0; axis < 3; ++axis ) {
		light.projector.origin[ axis ]	  = center[ axis ] - weightedNormal[ axis ] * range;
		light.origin[ axis ]			  = center[ axis ];
		light.projector.direction[ axis ] = weightedNormal[ axis ];
		light.projector.target[ axis ]	  = weightedNormal[ axis ] * light.projector.targetDepth;
		light.projector.start[ axis ]	  = light.projector.target[ axis ];
		light.projector.end[ axis ]		  = weightedNormal[ axis ] * light.projector.farDepth;
		light.projector.right[ axis ]	  = tangent[ axis ] * halfWidth;
		light.projector.up[ axis ]		  = up[ axis ] * halfHeight;
		light.color[ axis ]				  = emission.color[ axis ] * ( emission.intensity / 510.0f );
		if ( !bspView_t::FloatIsFinite( light.projector.origin[ axis ] ) ||
			 !bspView_t::FloatIsFinite( light.projector.right[ axis ] ) ||
			 !bspView_t::FloatIsFinite( light.projector.up[ axis ] ) ) {
			return false;
		}
	}
	return true;
}

struct surfaceOffsetOverride_t {
	int	  surface;
	float distance;
	bool  wallWash;
	bool  applied;
};

static bool ReadSurfaceOffsetOverrides( const char *sourceBsp, const bspView_t &bsp, const unsigned char *bytes,
										idList<surfaceOffsetOverride_t> &overrides ) {
	if ( sourceBsp == NULL ) {
		return true;
	}
	idStr source( sourceBsp );
	idStr basename;
	source.ExtractFileBase( basename );
	const idStr path = outputNamespace.Assets( "lights" ) + "surface_offsets/" + basename + ".txt";
	idFileLocal file( fileSystem->OpenFileRead( path, false ) );
	if ( static_cast<idFile *>( file ) == NULL ) {
		return true;
	}
	const int length = file->Length( );
	if ( length <= 0 || length > 65536 ) {
		return false;
	}
	idList<char> text;
	text.SetNum( length + 1 );
	if ( file->Read( text.Ptr( ), length ) != length ) {
		return false;
	}
	text[ length ] = '\0';
	idLexer lexer( LEXFL_NOERRORS | LEXFL_NOWARNINGS );
	idToken hash;
	if ( !lexer.LoadMemory( text.Ptr( ), length, path ) || !lexer.ExpectTokenString( "sha256" ) ||
		 !lexer.ReadToken( &hash ) || hash.Length( ) != 64 ) {
		return false;
	}
	unsigned char digest[ idCrypto::SHA256_DIGEST_BYTES ];
	idCrypto::SHA256( bytes, size_t( bsp.FileBytes( ) ), digest );
	const char hex[] = "0123456789abcdef";
	for ( int i = 0; i < idCrypto::SHA256_DIGEST_BYTES; ++i ) {
		if ( hash[ i * 2 ] != hex[ digest[ i ] >> 4 ] || hash[ i * 2 + 1 ] != hex[ digest[ i ] & 15 ] ) {
			return false;
		}
	}
	const int surfaceCount = bsp.RecordCount( LUMP_SURFACES );
	idToken	  token;
	while ( lexer.ReadToken( &token ) ) {
		const bool wallWash = token == "wallWash";
		if ( ( token != "surface" && !wallWash ) || overrides.Num( ) >= 1024 ) {
			return false;
		}
		surfaceOffsetOverride_t entry = { lexer.ParseInt( ), 0, wallWash, false };
		entry.distance				  = lexer.ParseFloat( );
		if ( lexer.HadError( ) || entry.surface < 0 || entry.surface >= surfaceCount ||
			 !bspView_t::FloatIsFinite( entry.distance ) || entry.distance < 0 || entry.distance > 10000 ) {
			return false;
		}
		for ( int i = 0; i < overrides.Num( ); ++i ) {
			if ( overrides[ i ].surface == entry.surface ) {
				return false;
			}
		}
		overrides.Append( entry );
	}
	return !lexer.HadError( );
}

static bool AimSurfaceLightAtAdjacentWall( const mapSurfaceLight_t &light, const surfaceLightSettings_t &profile,
										   const bspView_t &bsp, const bspModel_t &model,
										   const worldTriangleTrace_t *triangles, const bspSettings_t &limits,
										   uint64_t &work, float aim[ 3 ], float &padding ) {
	const idVec3 right( light.flareRight[ 0 ], light.flareRight[ 1 ], light.flareRight[ 2 ] );
	const idVec3 up( light.flareUp[ 0 ], light.flareUp[ 1 ], light.flareUp[ 2 ] );
	const float	 shortWidth = fminf( right.Length( ), up.Length( ) );
	if ( shortWidth <= 0 || fmaxf( right.Length( ), up.Length( ) ) < 3 * shortWidth ) {
		return true;
	}
	const idVec3 side	 = ( right.LengthSqr( ) < up.LengthSqr( ) ? right : up ) / shortWidth;
	const float	 reach	 = shortWidth + 12;
	double		 closest = 1;
	for ( int sign = -1; sign <= 1; sign += 2 ) {
		double start[ 3 ];
		double end[ 3 ];
		for ( int axis = 0; axis < 3; ++axis ) {
			start[ axis ] = light.origin[ axis ] + light.projector.direction[ axis ] * 16;
			end[ axis ]	  = start[ axis ] + side[ axis ] * reach * sign;
		}
		double fraction;
		if ( triangles != NULL ) {
			worldTriangleHit_t hit;
			if ( !triangles->Trace( start, end, light.sourceSurface, limits, work, hit ) ) {
				return false;
			}
			fraction = hit.fraction;
		} else {
			worldRay_t hit;
			if ( !TraceWorldRay( bsp, model, start, end, limits, work, hit ) ) {
				return false;
			}
			fraction = hit.startSolid ? 1 : hit.fraction;
		}
		if ( fraction > 0 && fraction < closest ) {
			closest = fraction;
			for ( int axis = 0; axis < 3; ++axis ) {
				aim[ axis ] = side[ axis ] * sign * profile.wallAimSlope;
			}
			padding = profile.wallAperturePadding;
		}
	}
	return true;
}

struct surfaceMaskImage_t {
	int							  shader		 = -1;
	int							  projectors	 = 0;
	int							  nonAffineFaces = 0;
	idList<byte>				  pixels;
	int							  width	 = 0;
	int							  height = 0;
	bool						  stripFalloff = false;
};

static float ChooseSurfaceMaskStrip( const surfaceMaskImage_t &mask, const float uv[ 2 ][ 3 ], int shortAxis ) {
	// Prefer the center, then try nearby offsets if a frame or seam occupies it.
	const float positions[]	 = { .5f, .45f, .55f, .4f, .6f, .35f, .65f, .3f, .7f };
	float		bestPosition = positions[ 0 ];
	int			best		 = 0;
	for ( const float position : positions ) {
		int brightness = 0;
		for ( int i = 0; i < 64; ++i ) {
			const float along = ( i + .5f ) / 64;
			const float u	  = uv[ 0 ][ 2 ] + uv[ 0 ][ shortAxis ] * position + uv[ 0 ][ 1 - shortAxis ] * along;
			const float v	  = uv[ 1 ][ 2 ] + uv[ 1 ][ shortAxis ] * position + uv[ 1 ][ 1 - shortAxis ] * along;
			const int	x	  = Min( mask.width - 1, int( ( u - floorf( u ) ) * mask.width ) );
			const int	y	  = Min( mask.height - 1, int( ( v - floorf( v ) ) * mask.height ) );
			brightness += mask.pixels[ ( y * mask.width + x ) * 4 ];
		}
		if ( brightness > best ) {
			best		 = brightness;
			bestPosition = position;
			if ( position == .5f && best >= 64 * 64 ) {
				break;
			}
		}
	}
	return bestPosition;
}

static void RestoreWallWashAperture( mapSurfaceLight_t &light ) {
	lightProjector_t &spot = light.projector;
	for ( int axis = 0; axis < 3; ++axis ) {
		spot.right[ axis ] = light.flareRight[ axis ] * spot.targetDepth / light.apexOffset;
		spot.up[ axis ]	   = light.flareUp[ axis ] * spot.targetDepth / light.apexOffset;
	}
}

static bool SurfaceMaskUV( const surfaceMesh_t &mesh, const mapSurfaceLight_t &light, float uv[ 2 ][ 3 ] ) {
	// Some compiled light panels have vertices snapped independently to the BSP grid.
	const float				planeTolerance = light.supplementalGlow && mesh.source.type == MST_PLANAR ? 0.125f : 0.01f;
	const lightProjector_t &spot = light.projector;
	const idVec3			origin( spot.origin[ 0 ], spot.origin[ 1 ], spot.origin[ 2 ] );
	const idVec3			forward( spot.direction[ 0 ], spot.direction[ 1 ], spot.direction[ 2 ] );
	const idVec3			right( spot.right[ 0 ], spot.right[ 1 ], spot.right[ 2 ] );
	const idVec3			up( spot.up[ 0 ], spot.up[ 1 ], spot.up[ 2 ] );
	const idVec3			target( spot.target[ 0 ], spot.target[ 1 ], spot.target[ 2 ] );
	const float				targetDepth = target * forward;
	if ( targetDepth <= 0 ) {
		return false;
	}

	// Solve the authored affine UV basis from the largest source triangle.
	float largestArea = 0;
	int	  triangle	  = -1;
	for ( int i = 0; i < mesh.indices.Num( ); i += 3 ) {
		const float *aXYZ = mesh.vertices[ mesh.indices[ i ] ].xyz;
		const idVec3 a( aXYZ[ 0 ], aXYZ[ 1 ], aXYZ[ 2 ] );
		const float *bXYZ = mesh.vertices[ mesh.indices[ i + 1 ] ].xyz;
		const idVec3 b( bXYZ[ 0 ], bXYZ[ 1 ], bXYZ[ 2 ] );
		const float *cXYZ = mesh.vertices[ mesh.indices[ i + 2 ] ].xyz;
		const idVec3 c( cXYZ[ 0 ], cXYZ[ 1 ], cXYZ[ 2 ] );
		const float	 area = ( b - a ).Cross( c - a ).LengthSqr( );
		if ( area > largestArea ) {
			triangle	= i;
			largestArea = area;
		}
	}
	if ( triangle < 0 ) {
		return false;
	}
	const meshVertex_t &first  = mesh.vertices[ mesh.indices[ triangle ] ];
	const meshVertex_t &second = mesh.vertices[ mesh.indices[ triangle + 1 ] ];
	const meshVertex_t &third  = mesh.vertices[ mesh.indices[ triangle + 2 ] ];
	const idVec3		a( first.xyz[ 0 ], first.xyz[ 1 ], first.xyz[ 2 ] );
	const idVec3		ab			= idVec3( second.xyz[ 0 ], second.xyz[ 1 ], second.xyz[ 2 ] ) - a;
	const idVec3		ac			= idVec3( third.xyz[ 0 ], third.xyz[ 1 ], third.xyz[ 2 ] ) - a;
	const idVec3		normal		= ab.Cross( ac );
	const idVec3		gradientB	= ac.Cross( normal ) / largestArea;
	const idVec3		gradientC	= normal.Cross( ab ) / largestArea;
	const float			sourceDepth = ( a - origin ) * forward;
	if ( sourceDepth <= 0 ) {
		return false;
	}

	// Sample the projection on the emitting plane, before the cone widens.
	// The renderer flips the projection's T axis relative to light_up.
	const float	 scale	= sourceDepth / targetDepth;
	const idVec3 corner = origin + ( target - right + up ) * scale;
	for ( int axis = 0; axis < 2; ++axis ) {
		const idVec3 gradient =
			gradientB * ( second.st[ axis ] - first.st[ axis ] ) + gradientC * ( third.st[ axis ] - first.st[ axis ] );
		uv[ axis ][ 0 ] = 2 * scale * ( gradient * right );
		uv[ axis ][ 1 ] = -2 * scale * ( gradient * up );
		uv[ axis ][ 2 ] = first.st[ axis ] + gradient * ( corner - a );
	}
	for ( int i = 0; i < mesh.vertices.Num( ); ++i ) {
		const meshVertex_t &vertex = mesh.vertices[ i ];
		const idVec3		point( vertex.xyz[ 0 ], vertex.xyz[ 1 ], vertex.xyz[ 2 ] );
		if ( fabsf( ( point - a ) * forward ) > planeTolerance ) {
			return false;
		}
		for ( int axis = 0; axis < 2; ++axis ) {
			const float uvValue = first.st[ axis ] +
								  ( ( point - a ) * gradientB ) * ( second.st[ axis ] - first.st[ axis ] ) +
								  ( ( point - a ) * gradientC ) * ( third.st[ axis ] - first.st[ axis ] );
			if ( fabsf( uvValue - vertex.st[ axis ] ) > .01f ) {
				return false;
			}
		}
	}
	return true;
}

static idVec3 SurfacePosition( const meshVertex_t &vertex ) {
	return idVec3( vertex.xyz[ 0 ], vertex.xyz[ 1 ], vertex.xyz[ 2 ] );
}

static idVec2 ProjectSurfacePosition( const lightProjector_t &spot, const idVec3 &position ) {
	const idVec3 origin( spot.origin[ 0 ], spot.origin[ 1 ], spot.origin[ 2 ] );
	const idVec3 direction( spot.direction[ 0 ], spot.direction[ 1 ], spot.direction[ 2 ] );
	const idVec3 target( spot.target[ 0 ], spot.target[ 1 ], spot.target[ 2 ] );
	const idVec3 right( spot.right[ 0 ], spot.right[ 1 ], spot.right[ 2 ] );
	const idVec3 up( spot.up[ 0 ], spot.up[ 1 ], spot.up[ 2 ] );
	const idVec3 offset = position - origin;
	const float	 depth	= offset * direction;
	if ( depth <= 0 || right.LengthSqr( ) <= 0 || up.LengthSqr( ) <= 0 ) {
		return idVec2( idMath::INFINITY, idMath::INFINITY );
	}
	const idVec3 aperture = offset * ( ( target * direction ) / depth ) - target;
	return idVec2( ( aperture * right ) / right.LengthSqr( ), ( aperture * up ) / up.LengthSqr( ) );
}

static bool PreservesSurfaceAperture( const surfaceMesh_t &mesh, const lightProjector_t &original,
									  const lightProjector_t &fitted ) {
	// Side fitting may remove space beyond an emitter, but must preserve the rays that carry its mask.
	const float tolerance = .01f;
	for ( int i = 0; i < mesh.vertices.Num( ); ++i ) {
		const idVec3 vertex = SurfacePosition( mesh.vertices[ i ] );
		const idVec2 before = ProjectSurfacePosition( original, vertex );
		const idVec2 after	= ProjectSurfacePosition( fitted, vertex );
		for ( int axis = 0; axis < 2; ++axis ) {
			if ( fabsf( after[ axis ] ) > Max( 1.0f, fabsf( before[ axis ] ) ) + tolerance ) {
				return false;
			}
		}
	}
	return true;
}

static bool NeedsCurvedProjection( const surfaceMesh_t &mesh, const mapSurfaceLight_t &light ) {
	if ( mesh.source.type == MST_PATCH ) {
		return true;
	}
	if ( mesh.source.type == MST_PLANAR ) {
		return false;
	}
	const idVec3 center( light.origin[ 0 ], light.origin[ 1 ], light.origin[ 2 ] );
	const idVec3 forward( light.projector.direction[ 0 ], light.projector.direction[ 1 ],
						  light.projector.direction[ 2 ] );
	for ( int i = 0; i < mesh.vertices.Num( ); ++i ) {
		if ( fabsf( ( SurfacePosition( mesh.vertices[ i ] ) - center ) * forward ) > .125f ) {
			return true;
		}
	}
	return false;
}

static bool FitCurvedSurfaceProjector( const surfaceMesh_t &mesh, int subdivisions, mapSurfaceLight_t &light ) {
	lightProjector_t &spot = light.projector;
	idVec3			  center( light.origin[ 0 ], light.origin[ 1 ], light.origin[ 2 ] );
	idVec3			  forward( spot.direction[ 0 ], spot.direction[ 1 ], spot.direction[ 2 ] );
	idVec3			  up( spot.up[ 0 ], spot.up[ 1 ], spot.up[ 2 ] );
	if ( mesh.source.type == MST_PATCH ) {
		const int columns	 = ( mesh.source.patchWidth - 1 ) / 2;
		const int rows		 = ( mesh.source.patchHeight - 1 ) / 2;
		const int stride	 = subdivisions + 1;
		const int column	 = columns * subdivisions / 2;
		const int row		 = rows * subdivisions / 2;
		const int tile		 = ( row / subdivisions ) * columns + column / subdivisions;
		const int base		 = tile * stride * stride;
		const int x			 = column % subdivisions;
		const int y			 = row % subdivisions;
		center				 = SurfacePosition( mesh.vertices[ base + y * stride + x ] );
		const idVec3 tangent = SurfacePosition( mesh.vertices[ base + y * stride + x + 1 ] ) -
							   SurfacePosition( mesh.vertices[ base + y * stride + Max( 0, x - 1 ) ] );
		up					 = SurfacePosition( mesh.vertices[ base + ( y + 1 ) * stride + x ] ) -
							   SurfacePosition( mesh.vertices[ base + Max( 0, y - 1 ) * stride + x ] );
		idVec3 normal		 = tangent.Cross( up );
		if ( normal.Normalize( ) > .001f ) {
			forward = normal * forward < 0 ? -normal : normal;
		}
	}
	up -= forward * ( up * forward );
	if ( up.Normalize( ) < .001f ) {
		return false;
	}
	const idVec3 right = forward.Cross( up );
	// Keep the virtual apex behind all emitting triangles, including deeper bends.
	float setback = 32.0f;
	for ( int i = 0; i < mesh.vertices.Num( ); ++i ) {
		setback = Max( setback, 4.0f - ( SurfacePosition( mesh.vertices[ i ] ) - center ) * forward );
	}
	const idVec3 apex		= center - forward * setback;
	float		 nearDepth	= setback;
	float		 halfWidth	= 0;
	float		 halfHeight = 0;
	for ( int i = 0; i < mesh.vertices.Num( ); ++i ) {
		const idVec3 relative = SurfacePosition( mesh.vertices[ i ] ) - apex;
		const float	 depth	  = relative * forward;
		const float	 scale	  = setback / depth;
		nearDepth			  = Max( nearDepth, depth );
		halfWidth			  = Max( halfWidth, fabsf( relative * right ) * scale );
		halfHeight			  = Max( halfHeight, fabsf( relative * up ) * scale );
	}
	// Curved setup projects the mask from the mesh before clipping the volume.
	// The tangent cap clears the entire housing so the lens cannot shadow itself.
	nearDepth += 1.0f;
	const float sourceRange = spot.farDepth - light.apexOffset;
	const float farDepth	= nearDepth + Min( sourceRange, 120.0f );
	light.apexOffset		= setback;
	spot.nearDepth			= nearDepth;
	spot.farDepth			= farDepth;
	spot.targetDepth		= setback;
	for ( int axis = 0; axis < 3; ++axis ) {
		light.origin[ axis ]   = center[ axis ];
		spot.origin[ axis ]	   = apex[ axis ];
		spot.direction[ axis ] = forward[ axis ];
		spot.target[ axis ]	   = forward[ axis ] * setback;
		spot.right[ axis ]	   = right[ axis ] * Max( .5f, halfWidth * 1.12f );
		spot.up[ axis ]		   = up[ axis ] * Max( .5f, halfHeight * 1.12f );
		spot.start[ axis ]	   = forward[ axis ] * nearDepth;
		spot.end[ axis ]	   = forward[ axis ] * farDepth;
	}
	return true;
}

struct projectedSurfaceVertex_t {
	float x;
	float y;
	float inverseDepth;
};

static bool RasterizeCurvedSurfaceMask( const surfaceMesh_t &mesh, const mapSurfaceLight_t &light,
										const surfaceMaskImage_t *source, const bspSettings_t &limits, uint64_t &work,
										idList<byte> &mask ) {
	constexpr int  size	   = surfaceRectangleMask_t::SIZE;
	constexpr int  pixels  = size * size;
	const uint64_t scratch = uint64_t( mesh.vertices.Num( ) ) * sizeof( projectedSurfaceVertex_t ) +
							 pixels * ( sizeof( float ) + sizeof( byte ) );
	if ( scratch > limits.memoryLimit || work < uint64_t( mesh.vertices.Num( ) ) + pixels ) {
		return false;
	}
	work -= uint64_t( mesh.vertices.Num( ) ) + pixels;
	const lightProjector_t			&spot = light.projector;
	const idVec3					 apex( spot.origin[ 0 ], spot.origin[ 1 ], spot.origin[ 2 ] );
	const idVec3					 right( spot.right[ 0 ], spot.right[ 1 ], spot.right[ 2 ] );
	const idVec3					 up( spot.up[ 0 ], spot.up[ 1 ], spot.up[ 2 ] );
	const idVec3					 forward( spot.direction[ 0 ], spot.direction[ 1 ], spot.direction[ 2 ] );
	const float						 horizontal = spot.targetDepth / right.LengthSqr( );
	const float						 vertical	= spot.targetDepth / up.LengthSqr( );
	idList<projectedSurfaceVertex_t> vertices;
	vertices.SetNum( mesh.vertices.Num( ) );
	for ( int i = 0; i < vertices.Num( ); ++i ) {
		const idVec3 relative = SurfacePosition( mesh.vertices[ i ] ) - apex;
		const float	 z		  = relative * forward;
		if ( z <= 0 ) {
			return false;
		}
		vertices[ i ] = { ( .5f + .5f * ( relative * right ) * horizontal / z ) * size,
						  ( .5f - .5f * ( relative * up ) * vertical / z ) * size, 1.0f / z };
	}
	idList<float> depth;
	depth.SetNum( pixels );
	mask.SetNum( pixels );
	memset( depth.Ptr( ), 0, pixels * sizeof( float ) );
	memset( mask.Ptr( ), 0, pixels );
	for ( int i = 0; i < mesh.indices.Num( ); i += 3 ) {
		if ( work == 0 || ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) ) {
			return false;
		}
		--work;
		const int						ia			= mesh.indices[ i ];
		const int						ib			= mesh.indices[ i + 1 ];
		const int						ic			= mesh.indices[ i + 2 ];
		const projectedSurfaceVertex_t &a			= vertices[ ia ];
		const projectedSurfaceVertex_t &b			= vertices[ ib ];
		const projectedSurfaceVertex_t &c			= vertices[ ic ];
		const float						bx			= b.x - a.x;
		const float						by			= b.y - a.y;
		const float						cx			= c.x - a.x;
		const float						cy			= c.y - a.y;
		const float						determinant = bx * cy - by * cx;
		if ( fabsf( determinant ) < .0001f ) {
			continue;
		}
		const int left		= Max( 1, int( floorf( Min( a.x, Min( b.x, c.x ) ) ) ) );
		const int top		= Max( 1, int( floorf( Min( a.y, Min( b.y, c.y ) ) ) ) );
		const int rightEdge = Min( size - 2, int( ceilf( Max( a.x, Max( b.x, c.x ) ) ) ) );
		const int bottom	= Min( size - 2, int( ceilf( Max( a.y, Max( b.y, c.y ) ) ) ) );
		for ( int y = top; y <= bottom; ++y ) {
			for ( int x = left; x <= rightEdge; ++x ) {
				if ( work == 0 ) {
					return false;
				}
				--work;
				const float dx = x + .5f - a.x;
				const float dy = y + .5f - a.y;
				const float wb = ( dx * cy - dy * cx ) / determinant;
				const float wc = ( bx * dy - by * dx ) / determinant;
				const float wa = 1.0f - wb - wc;
				if ( Min( wa, Min( wb, wc ) ) < -.00001f ) {
					continue;
				}
				const float pa			 = wa * a.inverseDepth;
				const float pb			 = wb * b.inverseDepth;
				const float pc			 = wc * c.inverseDepth;
				const float inverseDepth = pa + pb + pc;
				const int	pixel		 = y * size + x;
				if ( inverseDepth <= depth[ pixel ] ) {
					continue;
				}
				depth[ pixel ] = inverseDepth;
				byte value	   = 255;
				if ( source != NULL ) {
					const float *uvA = mesh.vertices[ ia ].st;
					const float *uvB = mesh.vertices[ ib ].st;
					const float *uvC = mesh.vertices[ ic ].st;
					const float	 u	 = ( pa * uvA[ 0 ] + pb * uvB[ 0 ] + pc * uvC[ 0 ] ) / inverseDepth;
					const float	 v	 = ( pa * uvA[ 1 ] + pb * uvB[ 1 ] + pc * uvC[ 1 ] ) / inverseDepth;
					const int	 sx	 = Min( source->width - 1, int( ( u - floorf( u ) ) * source->width ) );
					const int	 sy	 = Min( source->height - 1, int( ( v - floorf( v ) ) * source->height ) );
					value			 = source->pixels[ ( sy * source->width + sx ) * 4 ];
				}
				mask[ pixel ] = value;
			}
		}
	}
	return true;
}

static const surfaceRectangleMask_t *FindSurfaceRectangleMask( const mapSurfaceLight_t		  &light,
															   idList<surfaceRectangleMask_t> &cache,
															   const bspSettings_t &limits, uint64_t &work ) {
	surfaceRectangleMask_t mask;
	if ( !SurfaceRectangleMaskBounds( light, mask.bounds ) ) {
		return NULL;
	}
	for ( int i = 0; i < cache.Num( ); ++i ) {
		if ( memcmp( cache[ i ].bounds, mask.bounds, sizeof( mask.bounds ) ) == 0 ) {
			return &cache[ i ];
		}
	}
	const uint64_t cost = 2 * surfaceRectangleMask_t::SIZE * 13;
	if ( work < cost || uint64_t( cache.Num( ) + 16 ) * sizeof( mask ) > limits.memoryLimit ||
		 ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) ) {
		return NULL;
	}
	work -= cost;
	GenerateSurfaceRectangleMask( mask );
	return &cache[ cache.Append( mask ) ];
}

static bool WriteSurfaceRamp( idFile &file, const mapSurfaceLight_t &light, bool depth, const bspSettings_t &limits,
							  const surfaceMaskImage_t *mask, const float uv[ 2 ][ 3 ], uint64_t &imageWork,
							  int fadeAxis, const surfaceRectangleMask_t *rectangle, const idList<byte> *curvedMask ) {
	const int size		   = surfaceRectangleMask_t::SIZE;
	const int rows		   = depth ? 1 : size;
	byte	  header[ 18 ] = { };
	header[ 2 ]			   = 2;
	header[ 13 ]		   = 1;
	header[ 14 ]		   = depth ? 1 : 0;
	header[ 15 ]		   = depth ? 0 : 1;
	header[ 16 ]		   = 24;
	header[ 17 ]		   = 32;
	if ( file.Write( header, sizeof( header ) ) != sizeof( header ) ) {
		return false;
	}
	const lightProjector_t &spot = light.projector;
	const idVec3			end( spot.end[ 0 ], spot.end[ 1 ], spot.end[ 2 ] );
	const idVec3			forward( spot.direction[ 0 ], spot.direction[ 1 ], spot.direction[ 2 ] );
	const idVec3			right( spot.right[ 0 ], spot.right[ 1 ], spot.right[ 2 ] );
	const idVec3			up( spot.up[ 0 ], spot.up[ 1 ], spot.up[ 2 ] );
	const double			nearest	 = spot.nearDepth - light.apexOffset;
	double					furthest = spot.farDepth - light.apexOffset;
	const float				minimum	 = end * forward - ( fabsf( end * right ) + fabsf( end * up ) ) / spot.targetDepth;
	if ( minimum > 0 ) {
		furthest = fmin( furthest, double( end.LengthSqr( ) ) / minimum - light.apexOffset );
	}
	const double areaRadiusSquared = double( light.emittingArea ) / 3.141592653589793;
	const double halfWidth		   = right.Length( );
	const double halfHeight		   = up.Length( );
	const bool	 longWidth		   = mask != NULL && mask->stripFalloff && halfWidth >= 4 * halfHeight;
	const bool	 longHeight		   = mask != NULL && mask->stripFalloff && halfHeight >= 4 * halfWidth;
	idVec3		 target( spot.target[ 0 ], spot.target[ 1 ], spot.target[ 2 ] );
	if ( light.sourceOffsetApplied ) {
		// The virtual source sets direction. Keep falloff relative to the fixture.
		target += idVec3( spot.origin[ 0 ] - light.origin[ 0 ], spot.origin[ 1 ] - light.origin[ 1 ],
						  spot.origin[ 2 ] - light.origin[ 2 ] );
	}
	const double centerRight = halfWidth > 0 ? double( target * right ) / halfWidth : 0;
	const double centerUp	 = halfHeight > 0 ? double( target * up ) / halfHeight : 0;
	byte		 row[ size * 3 ];
	idList<byte> ramp;
	if ( mask != NULL ) {
		if ( uint64_t( size * size * 4 ) + mask->pixels.NumAllocated( ) > limits.memoryLimit ) {
			return false;
		}
		ramp.SetNum( size * size * 4 );
	}
	for ( int y = 0; y < rows; ++y ) {
		if ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
			return false;
		}
		for ( int x = 0; x < size; ++x ) {
			byte value = 0;
			if ( x != 0 && x != size - 1 && ( depth || ( y != 0 && y != size - 1 ) ) ) {
				const double u		  = ( x + 0.5 ) / size;
				const double v		  = ( y + 0.5 ) / size;
				const double dz		  = nearest + u * ( furthest - nearest );
				const double dx		  = longWidth ? 0 : ( 2 * u - 1 ) * halfWidth + centerRight;
				const double dy		  = longHeight ? 0 : ( 2 * v - 1 ) * halfHeight - centerUp;
				const double response = depth
											? areaRadiusSquared / ( areaRadiusSquared + dz * dz )
											: pow( areaRadiusSquared / ( areaRadiusSquared + dx * dx + dy * dy ), 1.5 );
				double		 sideFade = 1;
				if ( fadeAxis >= 0 ) {
					const double coordinate = fadeAxis == 0 ? u : v;
					const double edge		= fmin( 1, fmin( coordinate, 1 - coordinate ) / .14 );
					sideFade				= edge * edge * ( 3 - 2 * edge );
				}
				if ( rectangle != NULL ) {
					sideFade = double( rectangle->coverage[ 0 ][ x ] ) * rectangle->coverage[ 1 ][ y ] / ( 255 * 255 );
				}
				value = curvedMask != NULL ? ( *curvedMask )[ y * size + x ]
										   : byte( ( fadeAxis >= 0 ? 1 : response ) * sideFade * 255 + 0.5 );
			}
			row[ x * 3 ]	 = value;
			row[ x * 3 + 1 ] = value;
			row[ x * 3 + 2 ] = value;
			if ( mask != NULL ) {
				const int pixel	  = ( y * size + x ) * 4;
				ramp[ pixel ]	  = value;
				ramp[ pixel + 1 ] = value;
				ramp[ pixel + 2 ] = value;
				ramp[ pixel + 3 ] = 255;
			}
		}
		if ( mask == NULL && file.Write( row, sizeof( row ) ) != sizeof( row ) ) {
			return false;
		}
	}
	if ( mask != NULL ) {
		if ( !ComposeEmissionProjection( mask->pixels, mask->width, mask->height, ramp, size, size, uv, limits,
										 imageWork ) ) {
			return false;
		}
		for ( int y = 0; y < size; ++y ) {
			for ( int x = 0; x < size; ++x ) {
				const byte value = ramp[ ( y * size + x ) * 4 ];
				row[ x * 3 ]	 = value;
				row[ x * 3 + 1 ] = value;
				row[ x * 3 + 2 ] = value;
			}
			if ( file.Write( row, sizeof( row ) ) != sizeof( row ) ) {
				return false;
			}
		}
	}
	return true;
}

static bool ExportSurfaceRamps( const char *stem, const mapSurfaceLight_t &light, const bspSettings_t &limits,
								idList<idStr> &owned, uint64_t &output, uint64_t &imageWork,
								const surfaceMaskImage_t *mask, const float uv[ 2 ][ 3 ], int fadeAxis,
								const surfaceRectangleMask_t *rectangle, const idList<byte> *curvedMask ) {
	idStr prefix = outputNamespace.Assets( "lights" ) + stem + va( "/surface_light_%d", light.sourceSurface );
	if ( light.scopedToOwner ) {
		prefix += va( "_owner_%d", light.boundMoverEntity );
	}
	for ( int i = 0; i < 2; ++i ) {
		const uint64_t pixels = i == 0 ? 256 * 256 : 256;
		const uint64_t bytes  = pixels * 3 + 18;
		const idStr	   path	  = prefix + ( i == 0 ? "_xy.tga" : "_z.tga" );
		const idStr	   staged = path + ".pending";
		if ( output < bytes || imageWork < pixels * ( i == 0 && mask != NULL ? 6 : 1 ) ||
			 fileSystem->ReadFile( path, NULL ) >= 0 || fileSystem->ReadFile( staged, NULL ) >= 0 ) {
			return false;
		}
		bool written;
		{
			idFileLocal file( fileSystem->OpenFileWrite( staged ) );
			written =
				static_cast<idFile *>( file ) != NULL &&
				WriteSurfaceRamp( *file, light, i != 0, limits, i == 0 ? mask : NULL, uv, imageWork,
								  i == 0 ? fadeAxis : -1, i == 0 ? rectangle : NULL, i == 0 ? curvedMask : NULL ) &&
				file->Sync( );
		}
		if ( !written || !fileSystem->PromoteFile( staged, path ) ) {
			fileSystem->RemoveFileChecked( staged );
			return false;
		}
		output -= bytes;
		imageWork -= pixels;
		owned.Append( path );
	}
	return true;
}
