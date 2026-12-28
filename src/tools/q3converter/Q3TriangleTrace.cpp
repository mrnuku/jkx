// Copyright (C) 2026 JKX
#include "Q3TriangleTrace.h"
#include "RavenFlags.h"
#include <float.h>
#include <math.h>
#include <string.h>

namespace q3converter {

static const int	MAX_WORLD_TRIANGLES = 1000000;
static const int	TRIANGLES_PER_LEAF	= 8;
static const double TRACE_EPSILON		= 0.01;

static bool TriangleWork( const bspSettings_t &limits, uint64_t &remaining, uint64_t charge = 1 ) {
	if ( charge > remaining || ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) ) {
		return false;
	}
	remaining -= charge;
	return true;
}

static void Cross( const double a[ 3 ], const double b[ 3 ], double out[ 3 ] ) {
	out[ 0 ] = a[ 1 ] * b[ 2 ] - a[ 2 ] * b[ 1 ];
	out[ 1 ] = a[ 2 ] * b[ 0 ] - a[ 0 ] * b[ 2 ];
	out[ 2 ] = a[ 0 ] * b[ 1 ] - a[ 1 ] * b[ 0 ];
}

static double Dot( const double a[ 3 ], const double b[ 3 ] ) {
	return a[ 0 ] * b[ 0 ] + a[ 1 ] * b[ 1 ] + a[ 2 ] * b[ 2 ];
}

uint64_t worldTriangleTrace_t::MemoryBytes( ) const {
	return uint64_t( triangles.NumAllocated( ) ) * sizeof( triangle_t ) +
		   uint64_t( nodes.NumAllocated( ) ) * sizeof( node_t );
}

bool worldTriangleTrace_t::Build( const bspView_t &bsp, const bool *opaqueMaterials, int materialCount,
								  const geometrySettings_t &settings, uint64_t &remainingWork,
								  const idList<staticOccluderTriangle_t> *native ) {
	triangles.Clear( );
	nodes.Clear( );
	worldTriangleTrace_t staged;
	if ( !bsp.IsValid( ) || !TriangleWork( settings.limits, remainingWork, 0 ) ) {
		return false;
	}
	if ( opaqueMaterials != NULL ) {
		if ( materialCount != bsp.RecordCount( LUMP_SHADERS ) ||
			 !staged.Collect( bsp, opaqueMaterials, settings, remainingWork ) ) {
			return false;
		}
	} else if ( materialCount != 0 || native == NULL ) {
		return false;
	}
	const uint64_t sourceBytes = uint64_t( bsp.FileBytes( ) ) + 4096;
	if ( native != NULL && native->Num( ) != 0 ) {
		const int worldCount = staged.triangles.Num( );
		if ( native->Num( ) > MAX_WORLD_TRIANGLES - worldCount ||
			 sourceBytes + staged.MemoryBytes( ) + uint64_t( worldCount + native->Num( ) ) * sizeof( triangle_t ) >
				 settings.limits.memoryLimit ) {
			return false;
		}
		if ( staged.triangles.NumAllocated( ) < worldCount + native->Num( ) ) {
			staged.triangles.Resize( worldCount + native->Num( ) );
		}
		for ( int i = 0; i < native->Num( ); ++i ) {
			if ( !TriangleWork( settings.limits, remainingWork ) ) {
				return false;
			}
			triangle_t triangle;
			memcpy( triangle.points, ( *native )[ i ].points, sizeof( triangle.points ) );
			// Stay outside BSP surface identity so surface projectors never self-ignore a prop.
			triangle.surface  = bsp.RecordCount( LUMP_SURFACES );
			triangle.triangle = i;
			for ( int corner = 0; corner < 3; ++corner ) {
				for ( int axis = 0; axis < 3; ++axis ) {
					const float value = triangle.points[ corner ][ axis ];
					if ( !( value >= -FLT_MAX && value <= FLT_MAX ) ) {
						return false;
					}
				}
			}
			staged.triangles.Append( triangle );
		}
	}
	if ( staged.triangles.Num( ) != 0 ) {
		const int nodeCapacity = staged.triangles.Num( ) * 2;
		if ( sourceBytes + staged.MemoryBytes( ) + uint64_t( nodeCapacity ) * sizeof( node_t ) >
			 settings.limits.memoryLimit ) {
			return false;
		}
		staged.nodes.Resize( nodeCapacity );
		if ( staged.BuildNode( 0, staged.triangles.Num( ), settings.limits, remainingWork ) != 0 ) {
			return false;
		}
	}
	triangles.Swap( staged.triangles );
	nodes.Swap( staged.nodes );
	return true;
}

bool worldTriangleTrace_t::Collect( const bspView_t &bsp, const bool *opaqueMaterials,
									const geometrySettings_t &settings, uint64_t &remainingWork ) {
	bspModel_t model;
	if ( !bsp.ReadModel( 0, model ) ) {
		return false;
	}
	const uint64_t sourceBytes = uint64_t( bsp.FileBytes( ) ) + 4096;
	for ( int index = 0; index < model.surfaceCount; ++index ) {
		const int	 surfaceIndex = model.firstSurface + index;
		bspSurface_t surface;
		bspShader_t	 shader;
		if ( !TriangleWork( settings.limits, remainingWork ) || !bsp.ReadSurface( surfaceIndex, surface ) ||
			 !bsp.ReadShader( surface.shader, shader ) ) {
			return false;
		}
		if ( !opaqueMaterials[ surface.shader ] || surface.type == MST_FLARE ||
			 ( shader.surfaceFlags & ( raven::SURF_SKY | raven::SURF_NODRAW ) ) != 0 ||
			 ( shader.contents & ( raven::CONTENTS_FOG | raven::CONTENTS_SLIME | raven::CONTENTS_TRANSLUCENT ) ) !=
				 0 ) {
			continue;
		}
		if ( sourceBytes + MemoryBytes( ) >= settings.limits.memoryLimit ) {
			return false;
		}
		geometrySettings_t decode = settings;
		decode.limits.memoryLimit -= size_t( MemoryBytes( ) );
		decode.limits.maximumReferences = remainingWork;
		surfaceMesh_t		 mesh;
		geometryDiagnostic_t diagnostic;
		if ( !DecodeSurface( bsp, surfaceIndex, decode, mesh, diagnostic ) ||
			 diagnostic.referencesProcessed > remainingWork ) {
			return false;
		}
		remainingWork -= diagnostic.referencesProcessed;
		if ( !mesh.renderable ) {
			continue;
		}
		const uint64_t decodedBytes = uint64_t( mesh.vertices.NumAllocated( ) ) * sizeof( meshVertex_t ) +
									  uint64_t( mesh.indices.NumAllocated( ) ) * sizeof( int );
		for ( int base = 0; base < mesh.indices.Num( ); base += 3 ) {
			if ( !TriangleWork( settings.limits, remainingWork ) ) {
				return false;
			}
			triangle_t triangle;
			triangle.surface  = surfaceIndex;
			triangle.triangle = base / 3;
			for ( int corner = 0; corner < 3; ++corner ) {
				memcpy( triangle.points[ corner ], mesh.vertices[ mesh.indices[ base + corner ] ].xyz,
						sizeof( triangle.points[ corner ] ) );
				for ( int axis = 0; axis < 3; ++axis ) {
					const float coordinate = triangle.points[ corner ][ axis ];
					if ( !( coordinate >= -FLT_MAX && coordinate <= FLT_MAX ) ) {
						return false;
					}
				}
			}
			double edgeA[ 3 ];
			double edgeB[ 3 ];
			double normal[ 3 ];
			for ( int axis = 0; axis < 3; ++axis ) {
				edgeA[ axis ] = double( triangle.points[ 1 ][ axis ] ) - triangle.points[ 0 ][ axis ];
				edgeB[ axis ] = double( triangle.points[ 2 ][ axis ] ) - triangle.points[ 0 ][ axis ];
			}
			Cross( edgeA, edgeB, normal );
			if ( Dot( normal, normal ) <= 1e-14 ) {
				continue;
			}
			if ( triangles.Num( ) >= MAX_WORLD_TRIANGLES ) {
				return false;
			}
			if ( triangles.Num( ) == triangles.NumAllocated( ) ) {
				int capacity = triangles.Num( ) > 0 ? triangles.Num( ) * 2 : 256;
				if ( capacity > MAX_WORLD_TRIANGLES ) {
					capacity = MAX_WORLD_TRIANGLES;
				}
				const uint64_t peak =
					sourceBytes + MemoryBytes( ) + decodedBytes + uint64_t( capacity ) * sizeof( triangle_t );
				if ( peak > settings.limits.memoryLimit ) {
					return false;
				}
				triangles.Resize( capacity );
			}
			triangles.SetNum( triangles.Num( ) + 1, false );
			triangles[ triangles.Num( ) - 1 ] = triangle;
		}
	}
	return true;
}

int worldTriangleTrace_t::BuildNode( int first, int count, const bspSettings_t &limits, uint64_t &remainingWork ) {
	if ( !TriangleWork( limits, remainingWork ) ) {
		return -1;
	}
	node_t node = { };
	node.first	= first;
	node.count	= count;
	for ( int axis = 0; axis < 3; ++axis ) {
		node.minimum[ axis ] = FLT_MAX;
		node.maximum[ axis ] = -FLT_MAX;
	}
	for ( int i = first; i < first + count; ++i ) {
		if ( !TriangleWork( limits, remainingWork ) ) {
			return -1;
		}
		for ( int corner = 0; corner < 3; ++corner ) {
			for ( int axis = 0; axis < 3; ++axis ) {
				const float value	 = triangles[ i ].points[ corner ][ axis ];
				node.minimum[ axis ] = fminf( node.minimum[ axis ], value );
				node.maximum[ axis ] = fmaxf( node.maximum[ axis ], value );
			}
		}
	}
	const int index = nodes.Num( );
	nodes.SetNum( index + 1, false );
	nodes[ index ] = node;
	if ( count <= TRIANGLES_PER_LEAF ) {
		return index;
	}
	int axis = 0;
	for ( int i = 1; i < 3; ++i ) {
		if ( double( node.maximum[ i ] ) - node.minimum[ i ] > double( node.maximum[ axis ] ) - node.minimum[ axis ] ) {
			axis = i;
		}
	}
	const double split	= ( double( node.maximum[ axis ] ) + node.minimum[ axis ] ) * 0.5;
	int			 middle = first;
	for ( int i = first; i < first + count; ++i ) {
		if ( !TriangleWork( limits, remainingWork ) ) {
			return -1;
		}
		const triangle_t &tri = triangles[ i ];
		const double	  center =
			( double( tri.points[ 0 ][ axis ] ) + tri.points[ 1 ][ axis ] + tri.points[ 2 ][ axis ] ) / 3;
		if ( center < split ) {
			const triangle_t previous = triangles[ middle ];
			triangles[ middle ]		  = triangles[ i ];
			triangles[ i ]			  = previous;
			++middle;
		}
	}
	if ( middle - first < count / 4 || first + count - middle < count / 4 ) {
		middle = first + count / 2;
	}
	const int left	= BuildNode( first, middle - first, limits, remainingWork );
	const int right = left >= 0 ? BuildNode( middle, first + count - middle, limits, remainingWork ) : -1;
	if ( right < 0 ) {
		return -1;
	}
	nodes[ index ].left	 = left;
	nodes[ index ].right = right;
	nodes[ index ].count = 0;
	return index;
}

bool worldTriangleTrace_t::ValidHit( const triangle_t &tri, const double start[ 3 ], const double direction[ 3 ],
									 double nearFraction, worldTriangleHit_t &hit ) const {
	double edgeA[ 3 ];
	double edgeB[ 3 ];
	double offset[ 3 ];
	for ( int axis = 0; axis < 3; ++axis ) {
		edgeA[ axis ]  = double( tri.points[ 1 ][ axis ] ) - tri.points[ 0 ][ axis ];
		edgeB[ axis ]  = double( tri.points[ 2 ][ axis ] ) - tri.points[ 0 ][ axis ];
		offset[ axis ] = start[ axis ] - tri.points[ 0 ][ axis ];
	}
	double crossA[ 3 ];
	Cross( direction, edgeB, crossA );
	const double determinant = Dot( edgeA, crossA );
	if ( fabs( determinant ) <= 1e-12 ) {
		return false;
	}
	const double u = Dot( offset, crossA ) / determinant;
	double		 crossB[ 3 ];
	Cross( offset, edgeA, crossB );
	const double v		   = Dot( direction, crossB ) / determinant;
	const double fraction  = Dot( edgeB, crossB ) / determinant;
	const bool	 earlierId = tri.surface < hit.surface || ( tri.surface == hit.surface && tri.triangle < hit.triangle );
	if ( u < -1e-7 || v < -1e-7 || u + v > 1.0000001 || fraction <= nearFraction || fraction >= 1 ||
		 fraction > hit.fraction || ( fraction == hit.fraction && !earlierId ) ) {
		return false;
	}
	double normal[ 3 ];
	Cross( edgeA, edgeB, normal );
	const double scale = ( Dot( normal, direction ) < 0 ? -1 : 1 ) / sqrt( Dot( normal, normal ) );
	for ( int axis = 0; axis < 3; ++axis ) {
		hit.normal[ axis ] = normal[ axis ] * scale;
	}
	hit.fraction = fraction;
	hit.surface	 = tri.surface;
	hit.triangle = tri.triangle;
	return true;
}

bool worldTriangleTrace_t::Trace( const double start[ 3 ], const double end[ 3 ], int ignoredSurface,
								  const bspSettings_t &limits, uint64_t &remainingWork,
								  worldTriangleHit_t &out ) const {
	out = worldTriangleHit_t( );
	if ( !TriangleWork( limits, remainingWork, 0 ) ) {
		return false;
	}
	double direction[ 3 ];
	for ( int axis = 0; axis < 3; ++axis ) {
		if ( !( start[ axis ] >= -FLT_MAX && start[ axis ] <= FLT_MAX && end[ axis ] >= -FLT_MAX &&
				end[ axis ] <= FLT_MAX ) ) {
			return false;
		}
		direction[ axis ] = end[ axis ] - start[ axis ];
	}
	const double length = sqrt( Dot( direction, direction ) );
	if ( nodes.Num( ) == 0 || length <= TRACE_EPSILON ) {
		return true;
	}
	const double nearFraction = TRACE_EPSILON / length;
	int			 stack[ 64 ];
	int			 pending = 1;
	stack[ 0 ]			 = 0;
	worldTriangleHit_t hit;
	while ( pending > 0 ) {
		if ( !TriangleWork( limits, remainingWork ) ) {
			return false;
		}
		const node_t &node	= nodes[ stack[ --pending ] ];
		double		  first = nearFraction;
		double		  last	= hit.fraction;
		for ( int axis = 0; axis < 3 && first <= last; ++axis ) {
			const double lo = double( node.minimum[ axis ] ) - TRACE_EPSILON;
			const double hi = double( node.maximum[ axis ] ) + TRACE_EPSILON;
			if ( direction[ axis ] == 0 ) {
				if ( start[ axis ] < lo || start[ axis ] > hi ) {
					first = 2;
				}
				continue;
			}
			const double a = ( lo - start[ axis ] ) / direction[ axis ];
			const double b = ( hi - start[ axis ] ) / direction[ axis ];
			first		   = fmax( first, fmin( a, b ) );
			last		   = fmin( last, fmax( a, b ) );
		}
		if ( first > last ) {
			continue;
		}
		if ( node.count == 0 ) {
			if ( pending + 2 > int( sizeof( stack ) / sizeof( stack[ 0 ] ) ) ) {
				return false;
			}
			stack[ pending++ ] = node.right;
			stack[ pending++ ] = node.left;
			continue;
		}
		for ( int i = node.first; i < node.first + node.count; ++i ) {
			if ( !TriangleWork( limits, remainingWork ) ) {
				return false;
			}
			if ( triangles[ i ].surface != ignoredSurface ) {
				ValidHit( triangles[ i ], start, direction, nearFraction, hit );
			}
		}
	}
	out = hit;
	return true;
}

} // namespace q3converter
