// Copyright (C) 2026 JKX
struct bakedRun_t {
	int mesh;
	int first;
	int count;
};

struct bakedPlacement_t {
	idStr			   source;
	idVec3			   origin;
	idMat3			   axis;
	idVec3			   scale;
	idList<bakedRun_t> parts;
	idStr			   native;
	bool			   expanded	 = false;
	bool			   ambiguous = false;
};

static idVec3 CornerPosition( const surfaceMesh_t &mesh, int index ) {
	const float *xyz = mesh.vertices[ mesh.indices[ index ] ].xyz;
	return idVec3( xyz[ 0 ], xyz[ 1 ], xyz[ 2 ] );
}

static bool FitBakedBasis( const surfaceMesh_t &local, const surfaceMesh_t &world, int first, bakedPlacement_t &fit ) {
	const idVec3 anchor		 = CornerPosition( local, 0 );
	const idVec3 destination = CornerPosition( world, first );
	idMat3		 basis;
	idMat3		 target;
	idVec3		 normal;
	for ( int row = 0; row < 3; ++row ) {
		float best	 = 0;
		int	  corner = -1;
		for ( int i = 1; i < local.indices.Num( ); ++i ) {
			const idVec3 delta = CornerPosition( local, i ) - anchor;
			float		 score = delta.LengthSqr( );
			if ( row == 1 ) {
				score = basis[ 0 ].Cross( delta ).LengthSqr( );
			} else if ( row == 2 ) {
				score = idMath::Fabs( normal * delta );
			}
			if ( score > best ) {
				best   = score;
				corner = i;
			}
		}
		if ( corner < 0 || best < 1e-8f ) {
			return false;
		}
		basis[ row ]  = CornerPosition( local, corner ) - anchor;
		target[ row ] = CornerPosition( world, first + corner ) - destination;
		if ( row == 1 ) {
			normal = basis[ 0 ].Cross( basis[ 1 ] );
		}
	}
	if ( !basis.InverseSelf( ) ) {
		return false;
	}
	fit.axis = basis * target;
	for ( int i = 0; i < 3; ++i ) {
		fit.scale[ i ] = fit.axis[ i ].Normalize( );
		if ( !( fit.scale[ i ] > 0 && fit.scale[ i ] <= 1024 ) ) {
			return false;
		}
		if ( idMath::Fabs( fit.scale[ i ] - 1 ) < 1e-5f ) {
			fit.scale[ i ] = 1;
		}
	}
	if ( !( fit.axis.Determinant( ) > 0 ) || !( fit.axis * fit.axis.Transpose( ) ).IsIdentity( 1e-4f ) ) {
		return false;
	}
	fit.axis.OrthoNormalizeSelf( );
	fit.origin =
		destination - idVec3( anchor.x * fit.scale.x, anchor.y * fit.scale.y, anchor.z * fit.scale.z ) * fit.axis;
	return true;
}

static bool SameModelMaterial( const surfaceMesh_t &part, const surfaceMesh_t &world ) {
	idStr name = part.shader.name;
	if ( name.CheckExtension( ".tga" ) || name.CheckExtension( ".jpg" ) || name.CheckExtension( ".png" ) ) {
		name.StripFileExtension( );
	}
	if ( name.Icmp( world.shader.name ) == 0 ) {
		return true;
	}
	// Academy uses lightingDiffuse _b variants on separately lit MD3s and
	// the vertex-lit base on compiled geometry. This only admits a candidate.
	// MatchesBakedRun still verifies every transformed corner and UV on every part.
	return outputNamespace.academy && !idStr::Icmpn( world.shader.name, "models/", 7 ) &&
		   name.Icmp( va( "%s_b", world.shader.name ) ) == 0;
}

static bool MatchesBakedRun( const surfaceMesh_t &part, const surfaceMesh_t &world, int first,
							 const bakedPlacement_t &fit ) {
	for ( int i = 0; i < part.indices.Num( ); ++i ) {
		const meshVertex_t &src = part.vertices[ part.indices[ i ] ];
		const meshVertex_t &dst = world.vertices[ world.indices[ first + i ] ];
		const idVec3 scaled( src.xyz[ 0 ] * fit.scale.x, src.xyz[ 1 ] * fit.scale.y, src.xyz[ 2 ] * fit.scale.z );
		const idVec3 delta = fit.origin + scaled * fit.axis - CornerPosition( world, first + i );
		if ( delta.LengthSqr( ) > 0.03125f * 0.03125f || idMath::Fabs( src.st[ 0 ] - dst.st[ 0 ] ) > 1e-5f ||
			 idMath::Fabs( src.st[ 1 ] - dst.st[ 1 ] ) > 1e-5f ) {
			return false;
		}
	}
	return true;
}

static bool FindBakedParts( const idList<surfaceMesh_t> &parts, const idList<surfaceMesh_t> &world,
							bakedPlacement_t &fit, uint64_t &work, bool &complete ) {
	complete = false;
	for ( int p = 0; p < parts.Num( ); ++p ) {
		const int  count = parts[ p ].indices.Num( );
		bakedRun_t found = { -1, 0, count };
		for ( int j = 0; j < world.Num( ); ++j ) {
			if ( work == 0 ) {
				return false;
			}
			--work;
			if ( count <= 0 || world[ j ].indices.Num( ) % count || !SameModelMaterial( parts[ p ], world[ j ] ) ) {
				continue;
			}
			for ( int start = 0; start + count <= world[ j ].indices.Num( ); start += count ) {
				if ( work < uint64_t( count ) ) {
					return false;
				}
				work -= count;
				if ( MatchesBakedRun( parts[ p ], world[ j ], start, fit ) ) {
					if ( found.mesh >= 0 ) {
						return true;
					}
					found.mesh	= j;
					found.first = start;
				}
			}
		}
		if ( found.mesh < 0 ) {
			return true;
		}
		for ( int i = 0; i < fit.parts.Num( ); ++i ) {
			const bakedRun_t &other = fit.parts[ i ];
			if ( other.mesh == found.mesh && other.first < found.first + count &&
				 found.first < other.first + other.count ) {
				return true;
			}
		}
		fit.parts.Append( found );
	}
	complete = true;
	return true;
}

// Academy also compiled multi-part props as consecutive, unindexed faces.
// A compiled variant can lose triangles and have a different skin. Identify it
// by the complete part sequence, oriented UV triangles and one common scale.
static float ModelEdgeSum( const surfaceMesh_t &mesh ) {
	float total = 0;
	for ( int i = 0; i < mesh.indices.Num( ); i += 3 ) {
		for ( int j = 0; j < 3; ++j ) {
			total += ( CornerPosition( mesh, i + j ) - CornerPosition( mesh, i + ( j + 1 ) % 3 ) ).LengthSqr( );
		}
	}
	return total;
}

static bool MatchesExpandedPart( const surfaceMesh_t &part, const surfaceMesh_t &draw, float scale, uint64_t &work ) {
	idList<bool> used;
	used.SetNum( part.indices.Num( ) / 3 );
	for ( int i = 0; i < used.Num( ); ++i ) {
		used[ i ] = false;
	}
	for ( int i = 0; i < draw.indices.Num( ); i += 3 ) {
		bool found = false;
		for ( int j = 0; j < part.indices.Num( ) && !found; ++j ) {
			if ( work == 0 ) {
				return false;
			}
			--work;
			if ( used[ j / 3 ] ) {
				continue;
			}
			found = true;
			for ( int v = 0; v < 3; ++v ) {
				const int			local = j - j % 3 + ( j + v ) % 3;
				const int			next  = j - j % 3 + ( j + v + 1 ) % 3;
				const meshVertex_t &a	  = part.vertices[ part.indices[ local ] ];
				const meshVertex_t &b	  = draw.vertices[ draw.indices[ i + v ] ];
				if ( idMath::Fabs( a.st[ 0 ] - b.st[ 0 ] ) > 1e-5f || idMath::Fabs( a.st[ 1 ] - b.st[ 1 ] ) > 1e-5f ) {
					found = false;
					break;
				}
				const float length = ( CornerPosition( part, local ) - CornerPosition( part, next ) ).Length( );
				const float compiled =
					( CornerPosition( draw, i + v ) - CornerPosition( draw, i + ( v + 1 ) % 3 ) ).Length( );
				// MD3 positions are quantized in 1/64 units at both ends of an edge.
				if ( idMath::Fabs( length * scale - compiled ) > scale * ( 2.0f / 64.0f ) ) {
					found = false;
					break;
				}
			}
			if ( found ) {
				used[ j / 3 ] = true;
			}
		}
		if ( !found ) {
			return false;
		}
	}
	return true;
}

static bool ExpandedModel( const idList<surfaceMesh_t> &parts, const idList<surfaceMesh_t> &world, int start,
						   bakedPlacement_t &fit, uint64_t &work ) {
	float	 scale = 0;
	idBounds bounds;
	bounds.Clear( );
	for ( int i = 0; i < parts.Num( ); ++i ) {
		const surfaceMesh_t &part  = parts[ i ];
		const surfaceMesh_t &draw  = world[ start + i ];
		const int			 count = draw.indices.Num( );
		if ( draw.sourceSurface != world[ start ].sourceSurface + i || count != draw.vertices.Num( ) ||
			 count > part.indices.Num( ) || !count || ( !i && count != part.indices.Num( ) ) ) {
			return false;
		}
		if ( !SameModelMaterial( part, draw ) ) {
			idStr prefix = part.shader.name;
			prefix.StripFileExtension( );
			prefix += "_";
			if ( !i || idStr::Icmpn( draw.shader.name, prefix, prefix.Length( ) ) ) {
				return false;
			}
		}
		if ( work <= uint64_t( count ) * 3 ) {
			work = 0;
			return false;
		}
		work -= uint64_t( count ) * 3;
		if ( !i ) {
			const float sum = ModelEdgeSum( part );
			if ( !( sum > 0 ) ) {
				return false;
			}
			scale = idMath::Sqrt( ModelEdgeSum( draw ) / sum );
			if ( !( scale > 0 && scale <= 1024 ) ) {
				return false;
			}
		}
		if ( !MatchesExpandedPart( part, draw, scale, work ) ) {
			return false;
		}
		for ( int k = 0; k < count; ++k ) {
			bounds.AddPoint( CornerPosition( draw, k ) );
		}
		const bakedRun_t run = { start + i, 0, count };
		fit.parts.Append( run );
	}
	fit.expanded = true;
	fit.origin	 = bounds.GetCenter( );
	fit.axis.Identity( );
	fit.scale.Set( 1, 1, 1 );
	return true;
}

static bool ExportExpandedModel( bakedPlacement_t &fit, const idList<surfaceMesh_t> &world, const idList<idStr> &names,
								 const char *stem, uint64_t held, uint64_t &work, uint64_t &output,
								 idList<idStr> &owned ) {
	lwoSettings_t		  settings;
	idList<surfaceMesh_t> meshes;
	idList<const char *>  materials;
	for ( int i = 0; i < fit.parts.Num( ); ++i ) {
		const surfaceMesh_t &draw = world[ fit.parts[ i ].mesh ];
		held += sizeof( draw ) + draw.vertices.Allocated( ) + draw.indices.Allocated( );
		if ( held >= settings.geometry.limits.memoryLimit || draw.source.shader < 0 ||
			 draw.source.shader >= names.Num( ) || names[ draw.source.shader ].IsEmpty( ) ) {
			return false;
		}
		materials.Append( names[ draw.source.shader ].c_str( ) );
		surfaceMesh_t &mesh = meshes[ meshes.Append( draw ) ];
		for ( int j = 0; j < mesh.vertices.Num( ); ++j ) {
			for ( int k = 0; k < 3; ++k ) {
				mesh.vertices[ j ].xyz[ k ] -= fit.origin[ k ];
			}
		}
	}
	fit.native = StaticModelPath( fit.source, fit.scale );
	fit.native.StripFileExtension( );
	fit.native += va( "_%s_%d.lwo", stem, meshes[ 0 ].sourceSurface );
	const idStr pending = fit.native + ".pending";
	if ( fileSystem->ReadFile( fit.native, NULL ) >= 0 || fileSystem->ReadFile( pending, NULL ) >= 0 ) {
		return false;
	}
	settings.geometry.limits.memoryLimit -= held;
	settings.geometry.limits.maximumReferences = work;
	settings.outputLimit					   = output;
	settings.materialNames					   = materials.Ptr( );
	settings.materialNameCount				   = materials.Num( );
	lwoReport_t report;
	bool		success;
	{
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		if ( static_cast<idFile *>( file ) == NULL ) {
			return false;
		}
		success = WriteLwoStaticMeshes( meshes, *file, settings, report ) && file->Sync( );
	}
	if ( !success || report.references > work || report.bytesWritten > output ||
		 !fileSystem->PromoteFile( pending, fit.native ) ) {
		fileSystem->RemoveFileChecked( pending );
		return false;
	}
	work -= report.references;
	output -= report.bytesWritten;
	owned.Append( fit.native );
	return true;
}

static bool RegisterBakedPlacement( idList<bakedPlacement_t> &placements, bakedPlacement_t &fit, uint64_t &held,
									uint64_t &work ) {
	for ( int q = 0; q < placements.Num( ); ++q ) {
		for ( int a = 0; a < fit.parts.Num( ); ++a ) {
			for ( int b = 0; b < placements[ q ].parts.Num( ); ++b ) {
				if ( work == 0 ) {
					return false;
				}
				--work;
				const bakedRun_t &x = fit.parts[ a ];
				const bakedRun_t &y = placements[ q ].parts[ b ];
				if ( x.mesh == y.mesh && x.first < y.first + y.count && y.first < x.first + x.count ) {
					placements[ q ].ambiguous = true;
					fit.ambiguous			  = true;
				}
			}
		}
	}
	held += sizeof( fit ) + fit.parts.Allocated( ) + fit.source.Length( ) + 1;
	placements.Append( fit );
	return true;
}

static bool ExportBakedModels( const bspView_t &bsp, const bspModel_t &model, const char *base, assetSet_t &assets,
							   uint64_t held, uint64_t &work, uint64_t &output, idList<idStr> &owned, idStr &entities,
							   const idList<idStr> &names, const char *stem, idList<int> &bakedSurfaces ) {
	geometrySettings_t	  settings;
	idList<surfaceMesh_t> world;
	for ( int i = model.firstSurface; i < model.firstSurface + model.surfaceCount; ++i ) {
		bspSurface_t surface;
		if ( !bsp.ReadSurface( i, surface ) ) {
			return false;
		}
		if ( surface.type != MST_TRIANGLE_SOUP || surface.indexCount == 0 ) {
			continue;
		}
		geometryDiagnostic_t diagnostic;
		settings.limits.maximumReferences = work;
		surfaceMesh_t mesh;
		if ( !DecodeSurface( bsp, i, settings, mesh, diagnostic ) || diagnostic.referencesProcessed > work ) {
			return false;
		}
		work -= diagnostic.referencesProcessed;
		if ( mesh.renderable ) {
			held += sizeof( mesh ) + mesh.vertices.Allocated( ) + mesh.indices.Allocated( );
			if ( held >= settings.limits.memoryLimit ) {
				return false;
			}
			world.Append( mesh );
		}
	}
	if ( world.Num( ) == 0 ) {
		return true;
	}
	idList<assetReference_t> files;
	settings.limits.maximumReferences = work;
	if ( !assets.List( "models", ".md3", files, settings.limits, true ) ) {
		return false;
	}
	work -= assets.Diagnostic( ).references;
	idList<bakedPlacement_t> placements;
	for ( int f = 0; f < files.Num( ); ++f ) {
		idList<unsigned char> bytes;
		idList<surfaceMesh_t> parts;
		if ( held + files.Allocated( ) + assets.MemoryBytes( ) >= settings.limits.memoryLimit ) {
			return false;
		}
		const uint64_t available = settings.limits.memoryLimit - held - files.Allocated( ) - assets.MemoryBytes( );
		if ( !assets.Read( files[ f ], bytes, Min( available, uint64_t( 64u * 1024u * 1024u ) ) ) ) {
			return false;
		}
		settings.limits.maximumReferences = work;
		bspSettings_t decodeLimits		  = settings.limits;
		decodeLimits.memoryLimit		  = size_t( available );
		if ( !ReadStaticMd3( bytes.Ptr( ), bytes.Num( ), decodeLimits, parts ) ) {
			continue;
		}
		const int firstPlacement = placements.Num( );
		for ( int p = 0; p < parts.Num( ); ++p ) {
			const int count	   = parts[ p ].indices.Num( );
			bool	  hasBasis = false;
			for ( int j = 0; j < world.Num( ); ++j ) {
				if ( work == 0 ) {
					return false;
				}
				--work;
				if ( !count || world[ j ].indices.Num( ) % count || !SameModelMaterial( parts[ p ], world[ j ] ) ) {
					continue;
				}
				for ( int start = 0; start + count <= world[ j ].indices.Num( ); start += count ) {
					if ( work < 4u * count ) {
						return false;
					}
					work -= 4u * count;
					bakedPlacement_t fit;
					if ( !FitBakedBasis( parts[ p ], world[ j ], start, fit ) ||
						 !MatchesBakedRun( parts[ p ], world[ j ], start, fit ) ) {
						continue;
					}
					bool complete;
					if ( !FindBakedParts( parts, world, fit, work, complete ) ) {
						return false;
					}
					if ( complete ) {
						hasBasis   = true;
						fit.source = files[ f ].name;
						if ( !RegisterBakedPlacement( placements, fit, held, work ) ) {
							return false;
						}
					}
				}
			}
			if ( hasBasis ) {
				break;
			}
		}
		if ( outputNamespace.academy && placements.Num( ) == firstPlacement && parts.Num( ) > 1 ) {
			for ( int j = 0; j <= world.Num( ) - parts.Num( ); ++j ) {
				if ( work == 0 ) {
					return false;
				}
				--work;
				bakedPlacement_t fit;
				if ( ExpandedModel( parts, world, j, fit, work ) ) {
					fit.source = files[ f ].name;
					if ( !RegisterBakedPlacement( placements, fit, held, work ) ) {
						return false;
					}
				}
			}
			continue;
		}
		idList<idVec3> scales;
		scales.Append( idVec3( 1, 1, 1 ) );
		for ( int i = firstPlacement; i < placements.Num( ); ++i ) {
			bakedPlacement_t &fit	   = placements[ i ];
			const idVec3	  measured = fit.scale;
			bool			  reused   = false;
			idVec3			  rounded;
			for ( int axis = 0; axis < 3; ++axis ) {
				rounded[ axis ] = float( atof( va( "%.6g", measured[ axis ] ) ) );
			}
			const int existing = scales.Num( );
			for ( int j = 0; j <= existing; ++j ) {
				fit.scale	 = j == existing ? rounded : scales[ j ];
				bool matches = true;
				for ( int k = 0; k < parts.Num( ); ++k ) {
					const bakedRun_t &run = fit.parts[ k ];
					if ( uint64_t( run.count ) > work ) {
						return false;
					}
					work -= run.count;
					if ( !MatchesBakedRun( parts[ k ], world[ run.mesh ], run.first, fit ) ) {
						matches = false;
						break;
					}
				}
				if ( matches ) {
					if ( j == existing ) {
						scales.Append( rounded );
					}
					reused = true;
					break;
				}
			}
			if ( !reused ) {
				fit.scale = measured;
				scales.Append( measured );
			}
		}
	}
	const int fitted = placements.Num( );
	if ( outputNamespace.academy ) {
		// The BSP compiler can change triangulation or merge unrelated instances.
		// Never overlay a fitted part, even if it owns only part of a draw surface.
		idList<int> covered;
		covered.AssureSize( world.Num( ), 0 );
		for ( int i = 0; i < fitted; ++i ) {
			const bakedPlacement_t &fit = placements[ i ];
			if ( !fit.ambiguous ) {
				for ( int j = 0; j < fit.parts.Num( ); ++j ) {
					const bakedRun_t &run = fit.parts[ j ];
					covered[ run.mesh ] += run.count;
				}
			}
		}
		for ( int i = 0; i < world.Num( ); ++i ) {
			const surfaceMesh_t &mesh = world[ i ];
			if ( covered[ i ] == mesh.indices.Num( ) ) {
				bakedSurfaces.Append( mesh.sourceSurface );
				continue;
			}
			if ( idStr::Icmpn( mesh.shader.name, "models/", 7 ) ) {
				continue;
			}
			if ( covered[ i ] ) {
				common->Warning( "jkxQ3Convert: partial model surface %d (%s), %d of %d indices fitted",
								 mesh.sourceSurface, mesh.shader.name, covered[ i ], mesh.indices.Num( ) );
				continue;
			}
			held += sizeof( bakedPlacement_t ) + sizeof( bakedRun_t );
			if ( held >= settings.limits.memoryLimit || uint64_t( mesh.indices.Num( ) ) > work ) {
				return false;
			}
			work -= mesh.indices.Num( );
			idBounds bounds;
			bounds.Clear( );
			for ( int j = 0; j < mesh.indices.Num( ); ++j ) {
				bounds.AddPoint( CornerPosition( mesh, j ) );
			}
			bakedPlacement_t fit;
			fit.expanded = true;
			fit.source	 = "models/compiled/surface.md3";
			fit.axis.Identity( );
			fit.scale.Set( 1, 1, 1 );
			fit.origin			 = bounds.GetCenter( );
			const bakedRun_t run = { i, 0, mesh.indices.Num( ) };
			fit.parts.Append( run );
			placements.Append( fit );
			bakedSurfaces.Append( mesh.sourceSurface );
		}
	}
	int emitted = 0;
	for ( int i = 0; i < placements.Num( ); ++i ) {
		bakedPlacement_t &fit = placements[ i ];
		if ( fit.ambiguous ) {
			continue;
		}
		if ( fit.expanded &&
			 !ExportExpandedModel( fit, world, names, stem, held + assets.MemoryBytes( ) + files.Allocated( ), work,
								   output, owned ) ) {
			return false;
		}
		if ( i >= fitted ) {
			const surfaceMesh_t &mesh = world[ fit.parts[ 0 ].mesh ];
			common->Printf( "jkxQ3Convert: unmatched model surface %d (%s), preserved %d triangles in %s\n",
							mesh.sourceSurface, mesh.shader.name, mesh.indices.Num( ) / 3, fit.native.c_str( ) );
		}
		for ( int j = 0; !fit.expanded && j < i; ++j ) {
			if ( !placements[ j ].expanded && !placements[ j ].native.IsEmpty( ) &&
				 fit.source == placements[ j ].source && fit.scale == placements[ j ].scale ) {
				fit.native = placements[ j ].native;
				break;
			}
		}
		if ( fit.native.IsEmpty( ) ) {
			mapScriptRunner_t pose = { };
			for ( int j = 0; j < 3; ++j ) {
				pose.placedScale[ j ] = fit.scale[ j ];
			}
			const placedMd3Export_t placed = { pose, assets, held, work, output };
			fit.native					   = StaticModelPath( fit.source, fit.scale );
			if ( !ExportStaticMd3( base, fit.source, NULL, &owned, NULL, &placed, true ) ) {
				return false;
			}
		}
		entities += va( "{\n\"classname\" \"func_static\"\n\"name\" \"baked_md3_%d\"\n\"model\" \"%s\"\n", i,
						fit.native.c_str( ) );
		// A pivot recovered from baked triangles can lie outside the playable hull.
		entities += "\"solid\" \"0\"\n\"noclipmodel\" \"1\"\n\"noFlood\" \"1\"\n";
		entities += va( "\"origin\" \"%.9g %.9g %.9g\"\n\"rotation\" \"", fit.origin.x, fit.origin.y, fit.origin.z );
		for ( int j = 0; j < 3; ++j ) {
			entities +=
				va( "%.9g %.9g %.9g%s", fit.axis[ j ].x, fit.axis[ j ].y, fit.axis[ j ].z, j == 2 ? "\"\n}\n" : " " );
		}
		++emitted;
	}
	const int preserved = placements.Num( ) - fitted;
	common->Printf( "jkxQ3Convert: recovered %d baked MD3 placements and %d unmatched model surfaces\n",
					emitted - preserved, preserved );
	return true;
}


enum sceneAlphaProof_t {
	SCENE_ALPHA_UNCHECKED,
	SCENE_RGBA_WHITE,
	SCENE_ALPHA_OPAQUE,
	SCENE_ALPHA_VARIABLE
};
