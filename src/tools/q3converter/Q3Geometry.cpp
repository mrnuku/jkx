// Copyright (C) 2026 JKX
#include "Q3Geometry.h"
#include "RavenFlags.h"

namespace q3converter {

void surfaceMesh_t::Clear( ) {
	vertices.Clear( );
	indices.Clear( );
	source		  = bspSurface_t( );
	shader		  = bspShader_t( );
	sourceSurface = -1;
	renderable	  = false;
	valid		  = false;
}

void collisionHull_t::Clear( ) {
	sides.Clear( );
	shader		= bspShader_t( );
	policy		= collisionPolicy_t( );
	sourceBrush = -1;
	areaPortal	= false;
	valid		= false;
}

static bool Cancelled( const geometrySettings_t &settings, int work ) {
	return ( work & 1023 ) == 0 && settings.limits.cancelled != NULL &&
		   settings.limits.cancelled( settings.limits.context );
}

static bool FailMesh( surfaceMesh_t &mesh, geometryDiagnostic_t &diagnostic, geometryError_t error ) {
	mesh.Clear( );
	diagnostic.error = error;
	return false;
}

static bool FailHull( collisionHull_t &hull, geometryDiagnostic_t &diagnostic, geometryError_t error ) {
	hull.Clear( );
	diagnostic.error = error;
	return false;
}

static void ConvertVertex( const bspVertex_t &source, meshVertex_t &out, geometryDiagnostic_t &diagnostic ) {
	for ( int axis = 0; axis < 3; ++axis ) {
		out.xyz[ axis ]	   = source.xyz[ axis ];
		out.normal[ axis ] = source.normal[ axis ];
	}
	for ( int axis = 0; axis < 2; ++axis ) {
		out.st[ axis ] = source.st[ axis ];
	}
	for ( int slot = 0; slot < 4; ++slot ) {
		for ( int axis = 0; axis < 2; ++axis ) {
			const float value = source.lightSt[ slot ][ axis ];
			if ( bspView_t::FloatIsFinite( value ) ) {
				out.lightSt[ slot ][ axis ] = value;
			} else {
				// Active UVs have already been validated. Keep invalid unused slots
				// from contaminating interpolation; original bytes remain in bsp.
				out.lightSt[ slot ][ axis ] = 0.0f;
				++diagnostic.sanitizedUnusedLightCoordinates;
			}
		}
		for ( int channel = 0; channel < 4; ++channel ) {
			out.color[ slot ][ channel ] = source.color[ slot ][ channel ] / 255.0f;
		}
	}
}

static meshVertex_t Blend( const meshVertex_t *controls, int width, int x, int y, float u, float v ) {
	meshVertex_t out	= { };
	const float	 a[ 3 ] = { ( 1.0f - u ) * ( 1.0f - u ), 2.0f * u * ( 1.0f - u ), u * u };
	const float	 b[ 3 ] = { ( 1.0f - v ) * ( 1.0f - v ), 2.0f * v * ( 1.0f - v ), v * v };
	for ( int j = 0; j < 3; ++j ) {
		for ( int i = 0; i < 3; ++i ) {
			const meshVertex_t &source = controls[ ( y + j ) * width + x + i ];
			const float			weight = a[ i ] * b[ j ];
			for ( int axis = 0; axis < 3; ++axis ) {
				out.xyz[ axis ] += weight * source.xyz[ axis ];
				out.normal[ axis ] += weight * source.normal[ axis ];
			}
			for ( int axis = 0; axis < 2; ++axis ) {
				out.st[ axis ] += weight * source.st[ axis ];
			}
			for ( int slot = 0; slot < 4; ++slot ) {
				for ( int axis = 0; axis < 2; ++axis ) {
					out.lightSt[ slot ][ axis ] += weight * source.lightSt[ slot ][ axis ];
				}
				for ( int channel = 0; channel < 4; ++channel ) {
					out.color[ slot ][ channel ] += weight * source.color[ slot ][ channel ];
				}
			}
		}
	}
	return out;
}

static bool FiniteVertex( const meshVertex_t &vertex ) {
	for ( int axis = 0; axis < 3; ++axis ) {
		if ( !bspView_t::FloatIsFinite( vertex.xyz[ axis ] ) || !bspView_t::FloatIsFinite( vertex.normal[ axis ] ) ) {
			return false;
		}
	}
	for ( int axis = 0; axis < 2; ++axis ) {
		if ( !bspView_t::FloatIsFinite( vertex.st[ axis ] ) ) {
			return false;
		}
	}
	for ( int slot = 0; slot < 4; ++slot ) {
		for ( int axis = 0; axis < 2; ++axis ) {
			if ( !bspView_t::FloatIsFinite( vertex.lightSt[ slot ][ axis ] ) ) {
				return false;
			}
		}
	}
	return true;
}

bool DecodeSurface( const bspView_t &bsp, int index, const geometrySettings_t &settings, surfaceMesh_t &mesh,
					geometryDiagnostic_t &diagnostic ) {
	mesh.Clear( );
	diagnostic			   = geometryDiagnostic_t( );
	diagnostic.sourceIndex = index;
	if ( !bsp.ReadSurface( index, mesh.source ) || !bsp.ReadShader( mesh.source.shader, mesh.shader ) ) {
		return FailMesh( mesh, diagnostic, GEOMETRY_BAD_SOURCE );
	}
	if ( settings.patchSubdivisions < 1 || settings.patchSubdivisions > 16 ) {
		return FailMesh( mesh, diagnostic, GEOMETRY_BAD_SETTINGS );
	}
	if ( Cancelled( settings, 0 ) ) {
		return FailMesh( mesh, diagnostic, GEOMETRY_CANCELLED );
	}
	mesh.sourceSurface = index;
	mesh.renderable	   = mesh.source.type != MST_FLARE && ( mesh.shader.surfaceFlags & raven::SURF_NODRAW ) == 0;
	if ( mesh.source.type == MST_FLARE ) {
		mesh.valid = true;
		return true;
	}
	const bool	   patch = mesh.source.type == MST_PATCH;
	const int	   steps = settings.patchSubdivisions;
	const uint64_t tiles =
		patch ? uint64_t( ( mesh.source.patchWidth - 1 ) / 2 ) * uint64_t( ( mesh.source.patchHeight - 1 ) / 2 ) : 0;
	const uint64_t vertexCount =
		patch ? tiles * uint64_t( steps + 1 ) * uint64_t( steps + 1 ) : uint64_t( mesh.source.vertexCount );
	const uint64_t indexCount =
		patch ? tiles * uint64_t( steps ) * uint64_t( steps ) * 6 : uint64_t( mesh.source.indexCount );
	const uint64_t controls	 = patch ? uint64_t( mesh.source.vertexCount ) : 0;
	diagnostic.requiredBytes = uint64_t( bsp.FileBytes( ) ) + sizeof( bspView_t ) + sizeof( surfaceMesh_t ) + 1024 +
							   ( vertexCount + controls ) * sizeof( meshVertex_t ) + indexCount * sizeof( int );
	if ( diagnostic.requiredBytes > settings.limits.memoryLimit ) {
		return FailMesh( mesh, diagnostic, GEOMETRY_MEMORY_LIMIT );
	}
	diagnostic.referencesProcessed = vertexCount + indexCount + controls;
	if ( diagnostic.referencesProcessed > settings.limits.maximumReferences ) {
		return FailMesh( mesh, diagnostic, GEOMETRY_WORK_LIMIT );
	}
	mesh.vertices.SetNum( int( vertexCount ) );
	mesh.indices.SetNum( int( indexCount ) );
	idList<meshVertex_t> controlVertices;
	if ( patch ) {
		controlVertices.SetNum( mesh.source.vertexCount );
	}
	for ( int i = 0; i < mesh.source.vertexCount; ++i ) {
		if ( Cancelled( settings, i ) ) {
			return FailMesh( mesh, diagnostic, GEOMETRY_CANCELLED );
		}
		bspVertex_t source;
		if ( !bsp.ReadVertex( mesh.source.firstVertex + i, source ) ) {
			return FailMesh( mesh, diagnostic, GEOMETRY_BAD_SOURCE );
		}
		ConvertVertex( source, patch ? controlVertices[ i ] : mesh.vertices[ i ], diagnostic );
	}
	if ( !patch ) {
		for ( int i = 0; i < mesh.source.indexCount; ++i ) {
			if ( Cancelled( settings, i ) ) {
				return FailMesh( mesh, diagnostic, GEOMETRY_CANCELLED );
			}
			if ( !bsp.ReadIndex( mesh.source.firstIndex + i, mesh.indices[ i ] ) ) {
				return FailMesh( mesh, diagnostic, GEOMETRY_BAD_SOURCE );
			}
		}
	} else {
		int nextVertex = 0;
		int nextIndex  = 0;
		for ( int y = 0; y + 2 < mesh.source.patchHeight; y += 2 ) {
			for ( int x = 0; x + 2 < mesh.source.patchWidth; x += 2 ) {
				const int base = nextVertex;
				for ( int j = 0; j <= steps; ++j ) {
					for ( int i = 0; i <= steps; ++i ) {
						if ( Cancelled( settings, nextVertex ) ) {
							return FailMesh( mesh, diagnostic, GEOMETRY_CANCELLED );
						}
						meshVertex_t &vertex = mesh.vertices[ nextVertex++ ];
						vertex = Blend( controlVertices.Ptr( ), mesh.source.patchWidth, x, y, float( i ) / steps,
										float( j ) / steps );
						if ( !FiniteVertex( vertex ) ) {
							return FailMesh( mesh, diagnostic, GEOMETRY_BAD_FLOAT );
						}
					}
				}
				for ( int j = 0; j < steps; ++j ) {
					for ( int i = 0; i < steps; ++i ) {
						const int a = base + j * ( steps + 1 ) + i;
						const int b = a + 1;
						const int c = a + steps + 1;
						const int d = c + 1;
						// Preserve Raven's clockwise id-coordinate convention.
						mesh.indices[ nextIndex++ ] = a;
						mesh.indices[ nextIndex++ ] = c;
						mesh.indices[ nextIndex++ ] = b;
						mesh.indices[ nextIndex++ ] = b;
						mesh.indices[ nextIndex++ ] = c;
						mesh.indices[ nextIndex++ ] = d;
					}
				}
			}
		}
	}
	mesh.valid = true;
	return true;
}

bool DecodeFogVolume( const bspView_t &bsp, int index, fogVolume_t &out ) {
	fogVolume_t volume = { };
	if ( !bsp.ReadFog( index, volume.source ) ) {
		return false;
	}
	volume.global = volume.source.brush == -1;
	if ( !volume.global ) {
		bspBrush_t brush;
		if ( !bsp.ReadBrush( volume.source.brush, brush ) ) {
			return false;
		}
		for ( int sideIndex = 0; sideIndex < 6; ++sideIndex ) {
			bspBrushSide_t side;
			bspPlane_t	   plane;
			if ( !bsp.ReadBrushSide( brush.firstSide + sideIndex, side ) || !bsp.ReadPlane( side.plane, plane ) ) {
				return false;
			}
			const int	axis  = sideIndex / 2;
			const int	bound = sideIndex % 2;
			const float sign  = bound == 0 ? -1.0f : 1.0f;
			for ( int component = 0; component < 3; ++component ) {
				if ( plane.normal[ component ] != ( component == axis ? sign : 0.0f ) ) {
					return false;
				}
			}
			volume.bounds[ bound ][ axis ] = sign * plane.distance;
			if ( bound == 1 && volume.bounds[ 0 ][ axis ] >= volume.bounds[ 1 ][ axis ] ) {
				return false;
			}
		}
		if ( volume.source.visibleSide >= 0 ) {
			bspBrushSide_t side;
			if ( !bsp.ReadBrushSide( brush.firstSide + volume.source.visibleSide, side ) ||
				 !bsp.ReadPlane( side.plane, volume.entryPlane ) ) {
				return false;
			}
			volume.hasEntryPlane = true;
		}
	}
	out = volume;
	return true;
}

collisionPolicy_t CollisionPolicy( uint32_t contents ) {
	collisionPolicy_t result = { };
	const bool		  solid	 = ( contents & raven::CONTENTS_SOLID ) != 0;
	result.blocksPlayers	 = solid || ( contents & raven::CONTENTS_PLAYERCLIP ) != 0;
	result.blocksActors		 = solid || ( contents & raven::CONTENTS_MONSTERCLIP ) != 0;
	result.blocksShots		 = solid || ( contents & raven::CONTENTS_SHOTCLIP ) != 0;
	result.restrictsBots	 = ( contents & raven::CONTENTS_BOTCLIP ) != 0;
	result.occludes =
		solid && ( contents & raven::CONTENTS_OPAQUE ) != 0 && ( contents & raven::CONTENTS_TRANSLUCENT ) == 0;
	result.sourceDetail = ( contents & raven::CONTENTS_DETAIL ) != 0;
	return result;
}

bool DecodeBrush( const bspView_t &bsp, int index, const geometrySettings_t &settings, collisionHull_t &hull,
				  geometryDiagnostic_t &diagnostic ) {
	hull.Clear( );
	diagnostic			   = geometryDiagnostic_t( );
	diagnostic.sourceIndex = index;
	bspBrush_t brush;
	if ( !bsp.ReadBrush( index, brush ) || !bsp.ReadShader( brush.shader, hull.shader ) ) {
		return FailHull( hull, diagnostic, GEOMETRY_BAD_SOURCE );
	}
	if ( Cancelled( settings, 0 ) ) {
		return FailHull( hull, diagnostic, GEOMETRY_CANCELLED );
	}
	diagnostic.requiredBytes = uint64_t( bsp.FileBytes( ) ) + sizeof( bspView_t ) + sizeof( collisionHull_t ) + 1024 +
							   uint64_t( brush.sideCount ) * sizeof( collisionSide_t );
	if ( diagnostic.requiredBytes > settings.limits.memoryLimit ) {
		return FailHull( hull, diagnostic, GEOMETRY_MEMORY_LIMIT );
	}
	diagnostic.referencesProcessed = uint64_t( brush.sideCount );
	if ( diagnostic.referencesProcessed > settings.limits.maximumReferences ) {
		return FailHull( hull, diagnostic, GEOMETRY_WORK_LIMIT );
	}
	hull.sourceBrush = index;
	hull.policy		 = CollisionPolicy( hull.shader.contents );
	hull.areaPortal =
		memcmp( hull.shader.name, "textures/system/areaportal", sizeof( "textures/system/areaportal" ) ) == 0;
	hull.sides.SetNum( brush.sideCount );
	for ( int i = 0; i < brush.sideCount; ++i ) {
		if ( Cancelled( settings, i ) ) {
			return FailHull( hull, diagnostic, GEOMETRY_CANCELLED );
		}
		collisionSide_t &side = hull.sides[ i ];
		side.sourceSide		  = brush.firstSide + i;
		if ( !bsp.ReadBrushSide( side.sourceSide, side.source ) || !bsp.ReadPlane( side.source.plane, side.plane ) ||
			 !bsp.ReadShader( side.source.shader, side.shader ) ) {
			return FailHull( hull, diagnostic, GEOMETRY_BAD_SOURCE );
		}
		side.compilerBevel = memcmp( side.shader.name, "noshader", sizeof( "noshader" ) ) == 0;
		if ( side.compilerBevel ) {
			++diagnostic.compilerBevelSides;
		}
	}
	// Keep all authored collision planes and stable side IDs, including bevels
	// and duplicates. The native compiler decides geometric validity later.
	hull.valid = true;
	return true;
}

namespace {
static bool RayStep( const bspSettings_t &limits, uint64_t &remainingWork ) {
	if ( remainingWork == 0 || ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) ) {
		return false;
	}
	--remainingWork;
	return true;
}

static double PlaneDistance( const bspPlane_t &plane, const double point[ 3 ] ) {
	return plane.normal[ 0 ] * point[ 0 ] + plane.normal[ 1 ] * point[ 1 ] + plane.normal[ 2 ] * point[ 2 ] -
		   plane.distance;
}

static bool TraceBrush( const bspView_t &bsp, int index, const double start[ 3 ], const double end[ 3 ],
						const bspSettings_t &limits, uint64_t &remainingWork, worldRay_t &hit ) {
	bspBrush_t	brush;
	bspShader_t shader;
	if ( !bsp.ReadBrush( index, brush ) || !bsp.ReadShader( brush.shader, shader ) ) {
		return false;
	}
	if ( !CollisionPolicy( shader.contents ).occludes || ( shader.surfaceFlags & raven::SURF_SKY ) != 0 ) {
		return true;
	}
	double enter	   = -1;
	double leave	   = 1;
	int	   entrySide   = -1;
	int	   entryShader = -1;
	bool   inside	   = true;
	for ( int i = 0; i < brush.sideCount; ++i ) {
		const int	   sideIndex = brush.firstSide + i;
		bspBrushSide_t side;
		bspPlane_t	   plane;
		if ( !RayStep( limits, remainingWork ) || !bsp.ReadBrushSide( sideIndex, side ) ||
			 !bsp.ReadPlane( side.plane, plane ) ) {
			return false;
		}
		const double first = PlaneDistance( plane, start );
		const double last  = PlaneDistance( plane, end );
		inside			   = inside && first < 0;
		if ( first >= 0 && last >= 0 ) {
			return true;
		}
		if ( first >= 0 && last < 0 ) {
			const double fraction = first / ( first - last );
			if ( fraction > enter ) {
				enter		= fraction;
				entrySide	= sideIndex;
				entryShader = side.shader;
			}
		} else if ( first < 0 && last >= 0 ) {
			const double fraction = first / ( first - last );
			if ( fraction < leave ) {
				leave = fraction;
			}
		}
		if ( enter >= leave || enter >= hit.fraction ) {
			return true;
		}
	}
	if ( inside && brush.sideCount >= 4 ) {
		hit.startSolid = true;
		hit.fraction   = 0;
		hit.brush	   = index;
		hit.side	   = -1;
	} else if ( entrySide >= 0 && brush.sideCount >= 4 ) {
		if ( !bsp.ReadShader( entryShader, shader ) ) {
			return false;
		}
		if ( ( shader.surfaceFlags & raven::SURF_SKY ) == 0 ) {
			hit.fraction = enter;
			hit.brush	 = index;
			hit.side	 = entrySide;
		}
	}
	return true;
}

struct rayCell_t {
	int	   node;
	double first;
	double last;
};
} // namespace

bool TraceWorldRay( const bspView_t &bsp, const bspModel_t &world, const double start[ 3 ], const double end[ 3 ],
					const bspSettings_t &limits, uint64_t &remainingWork, worldRay_t &out ) {
	out = worldRay_t( );
	rayCell_t stack[ 257 ];
	if ( !bsp.IsValid( ) || bsp.RecordCount( LUMP_NODES ) == 0 || sizeof( stack ) > limits.memoryLimit ) {
		return false;
	}
	worldRay_t hit;
	// MergeSubmapGeometry preserves the parent tree and shifts its inline
	// references past the inserted world hulls. Test those hulls once, using
	// the same mask, clipping and work budget as the leaf traversal below.
	const int treeBrushes = world.brushCount - bsp.SubmapBrushCount( world );
	for ( int i = treeBrushes; i < world.brushCount; ++i ) {
		if ( !RayStep( limits, remainingWork ) ||
			 !TraceBrush( bsp, world.firstBrush + i, start, end, limits, remainingWork, hit ) ) {
			return false;
		}
		if ( hit.startSolid ) {
			out = hit;
			return true;
		}
	}
	int		   pending = 1;
	stack[ 0 ]		   = { 0, 0, 1 };
	while ( pending != 0 ) {
		const rayCell_t cell = stack[ --pending ];
		if ( !RayStep( limits, remainingWork ) ) {
			return false;
		}
		if ( cell.first > hit.fraction ) {
			continue;
		}
		if ( cell.node < 0 ) {
			bspLeaf_t leaf;
			if ( !bsp.ReadLeaf( -1 - cell.node, leaf ) ) {
				return false;
			}
			for ( int i = 0; i < leaf.brushCount; ++i ) {
				int brush;
				if ( !RayStep( limits, remainingWork ) || !bsp.ReadLeafBrush( leaf.firstBrush + i, brush ) ) {
					return false;
				}
				if ( brush >= world.firstBrush && brush - world.firstBrush < treeBrushes &&
					 !TraceBrush( bsp, brush, start, end, limits, remainingWork, hit ) ) {
					return false;
				}
				if ( hit.startSolid ) {
					out = hit;
					return true;
				}
			}
			continue;
		}
		bspNode_t  node;
		bspPlane_t plane;
		if ( !bsp.ReadNode( cell.node, node ) || !bsp.ReadPlane( node.plane, plane ) ||
			 pending + 2 > int( sizeof( stack ) / sizeof( stack[ 0 ] ) ) ) {
			return false;
		}
		const double origin = PlaneDistance( plane, start );
		const double delta	= PlaneDistance( plane, end ) - origin;
		const double first	= origin + delta * cell.first;
		const double last	= origin + delta * cell.last;
		if ( first > 0 && last > 0 ) {
			stack[ pending++ ] = { node.children[ 0 ], cell.first, cell.last };
		} else if ( first < 0 && last < 0 ) {
			stack[ pending++ ] = { node.children[ 1 ], cell.first, cell.last };
		} else if ( delta == 0 ) {
			stack[ pending++ ] = { node.children[ 1 ], cell.first, cell.last };
			stack[ pending++ ] = { node.children[ 0 ], cell.first, cell.last };
		} else {
			const double crossing = -origin / delta;
			const double middle = crossing < cell.first ? cell.first : ( crossing > cell.last ? cell.last : crossing );
			const int	 nearSide = delta > 0 ? 1 : 0;
			stack[ pending++ ]	  = { node.children[ 1 - nearSide ], middle, cell.last };
			stack[ pending++ ]	  = { node.children[ nearSide ], cell.first, middle };
		}
	}
	out = hit;
	return true;
}

} // namespace q3converter
