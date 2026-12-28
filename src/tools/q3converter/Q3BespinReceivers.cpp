// Copyright (C) 2026 JKX
#include "Q3BespinReceivers.h"
#include "RavenFlags.h"
#include <float.h>
#include <math.h>

namespace q3converter {
namespace {
const int MAX_RECEIVERS = 8192;

static bool ReceiverWork( const bspSettings_t &limits, uint64_t &remaining, geometryDiagnostic_t &diagnostic ) {
	if ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
		diagnostic.error = GEOMETRY_CANCELLED;
		return false;
	}
	if ( remaining == 0 ) {
		diagnostic.error = GEOMETRY_WORK_LIMIT;
		return false;
	}
	--remaining;
	return true;
}

static bool ReadReceiverMesh( const bspView_t &bsp, int index, const geometrySettings_t &settings,
							  uint64_t &remainingWork, surfaceMesh_t &mesh, geometryDiagnostic_t &diagnostic ) {
	geometrySettings_t decode		= settings;
	decode.limits.maximumReferences = remainingWork;
	geometryDiagnostic_t decoded;
	if ( !DecodeSurface( bsp, index, decode, mesh, decoded ) ) {
		diagnostic.error = decoded.error;
		return false;
	}
	remainingWork -= decoded.referencesProcessed;
	return true;
}

static double TriangleArea( const meshVertex_t &a, const meshVertex_t &b, const meshVertex_t &c, double normal[ 3 ] ) {
	double u[ 3 ];
	double v[ 3 ];
	for ( int axis = 0; axis < 3; ++axis ) {
		u[ axis ] = double( b.xyz[ axis ] ) - a.xyz[ axis ];
		v[ axis ] = double( c.xyz[ axis ] ) - a.xyz[ axis ];
	}
	normal[ 0 ] = u[ 1 ] * v[ 2 ] - u[ 2 ] * v[ 1 ];
	normal[ 1 ] = u[ 2 ] * v[ 0 ] - u[ 0 ] * v[ 2 ];
	normal[ 2 ] = u[ 0 ] * v[ 1 ] - u[ 1 ] * v[ 0 ];
	return 0.5 * sqrt( normal[ 0 ] * normal[ 0 ] + normal[ 1 ] * normal[ 1 ] + normal[ 2 ] * normal[ 2 ] );
}

static double RadicalInverse( int index, int base ) {
	double factor = 1.0 / base;
	double value  = 0;
	while ( index != 0 ) {
		value += ( index % base ) * factor;
		index /= base;
		factor /= base;
	}
	return value;
}

static void SampleTriangle( const meshVertex_t &a, const meshVertex_t &b, const meshVertex_t &c,
							const double normal[ 3 ], double area, int index, bespinReceiver_t &receiver ) {
	const double r			  = sqrt( RadicalInverse( index + 1, 2 ) );
	const double s			  = RadicalInverse( index + 1, 3 );
	const double weights[ 3 ] = { 1 - r, r * ( 1 - s ), r * s };
	double		 authored[ 3 ];
	double		 lengthSquared = 0;
	for ( int axis = 0; axis < 3; ++axis ) {
		receiver.position[ axis ] =
			float( weights[ 0 ] * a.xyz[ axis ] + weights[ 1 ] * b.xyz[ axis ] + weights[ 2 ] * c.xyz[ axis ] );
		authored[ axis ] =
			weights[ 0 ] * a.normal[ axis ] + weights[ 1 ] * b.normal[ axis ] + weights[ 2 ] * c.normal[ axis ];
		lengthSquared += authored[ axis ] * authored[ axis ];
	}
	const bool	  validNormal = lengthSquared > 1e-12 && lengthSquared <= DBL_MAX;
	const double *direction	  = validNormal ? authored : normal;
	const double  length	  = validNormal ? sqrt( lengthSquared ) : area * 2;
	for ( int axis = 0; axis < 3; ++axis ) {
		receiver.normal[ axis ] = float( direction[ axis ] / length );
	}
}
} // namespace

bool SampleBespinReceivers( const bspView_t &bsp, const bool *receiveSurfaces, int receiveSurfaceCount, int sampleCount,
							const geometrySettings_t &settings, uint64_t &remainingWork,
							idList<bespinReceiver_t> &receivers, geometryDiagnostic_t &diagnostic ) {
	receivers.Clear( );
	diagnostic = geometryDiagnostic_t( );
	bspModel_t world;
	if ( !bsp.ReadModel( 0, world ) || world.surfaceCount <= 0 ) {
		diagnostic.error = GEOMETRY_BAD_SOURCE;
		return false;
	}
	if ( sampleCount <= 0 || sampleCount > MAX_RECEIVERS ||
		 receiveSurfaceCount != ( receiveSurfaces != NULL ? bsp.RecordCount( LUMP_SURFACES ) : 0 ) ) {
		diagnostic.error = GEOMETRY_BAD_SETTINGS;
		return false;
	}
	const uint64_t retainedBytes =
		uint64_t( world.surfaceCount ) * sizeof( double ) + uint64_t( sampleCount ) * sizeof( bespinReceiver_t ) + 4096;
	if ( uint64_t( bsp.FileBytes( ) ) + retainedBytes >= settings.limits.memoryLimit ) {
		diagnostic.error		 = GEOMETRY_MEMORY_LIMIT;
		diagnostic.requiredBytes = uint64_t( bsp.FileBytes( ) ) + retainedBytes;
		return false;
	}
	const uint64_t	   initialWork = remainingWork;
	geometrySettings_t decode	   = settings;
	decode.limits.memoryLimit -= size_t( retainedBytes );
	idList<double> cumulative;
	cumulative.SetNum( world.surfaceCount );
	idList<bespinReceiver_t> result;
	result.SetNum( sampleCount );
	double total  = 0;
	int	   sample = 0;
	for ( int pass = 0; pass < 2; ++pass ) {
		for ( int i = 0; i < world.surfaceCount; ++i ) {
			const int index		   = world.firstSurface + i;
			diagnostic.sourceIndex = index;
			if ( !ReceiverWork( settings.limits, remainingWork, diagnostic ) ) {
				return false;
			}
			const double before = i > 0 ? cumulative[ i - 1 ] : 0;
			if ( pass == 0 ) {
				cumulative[ i ] = total;
				bspSurface_t surface;
				bspShader_t	 shader;
				if ( !bsp.ReadSurface( index, surface ) || !bsp.ReadShader( surface.shader, shader ) ) {
					diagnostic.error = GEOMETRY_BAD_SOURCE;
					return false;
				}
				if ( ( receiveSurfaces != NULL && !receiveSurfaces[ index ] ) || surface.type == MST_FLARE ||
					 ( shader.surfaceFlags & ( raven::SURF_SKY | raven::SURF_NODRAW ) ) != 0 ||
					 ( shader.contents & raven::CONTENTS_FOG ) != 0 ) {
					continue;
				}
			} else if ( cumulative[ i ] <= before || sample == sampleCount ||
						total * ( ( sample + 0.5 ) / sampleCount ) >= cumulative[ i ] ) {
				continue;
			}
			surfaceMesh_t mesh;
			if ( !ReadReceiverMesh( bsp, index, decode, remainingWork, mesh, diagnostic ) ) {
				return false;
			}
			if ( !mesh.renderable ) {
				continue;
			}
			double areaEnd = before;
			for ( int j = 0; j < mesh.indices.Num( ); j += 3 ) {
				if ( !ReceiverWork( settings.limits, remainingWork, diagnostic ) ) {
					return false;
				}
				const meshVertex_t &a = mesh.vertices[ mesh.indices[ j ] ];
				const meshVertex_t &b = mesh.vertices[ mesh.indices[ j + 1 ] ];
				const meshVertex_t &c = mesh.vertices[ mesh.indices[ j + 2 ] ];
				double				normal[ 3 ];
				const double		area = TriangleArea( a, b, c, normal );
				if ( !( area >= 0 && area <= DBL_MAX ) ) {
					diagnostic.error = GEOMETRY_BAD_FLOAT;
					return false;
				}
				if ( area <= 1e-7 ) {
					continue;
				}
				areaEnd += area;
				if ( pass == 1 ) {
					while ( sample < sampleCount && total * ( ( sample + 0.5 ) / sampleCount ) < areaEnd ) {
						if ( !ReceiverWork( settings.limits, remainingWork, diagnostic ) ) {
							return false;
						}
						SampleTriangle( a, b, c, normal, area, sample, result[ sample ] );
						result[ sample ].sourceSurface = index;
						++sample;
					}
				}
			}
			if ( pass == 0 ) {
				total			= areaEnd;
				cumulative[ i ] = total;
			}
		}
		if ( !( total > 0 && total <= DBL_MAX ) ) {
			diagnostic.error = GEOMETRY_BAD_SOURCE;
			return false;
		}
	}
	if ( sample != sampleCount ) {
		diagnostic.error = GEOMETRY_BAD_SOURCE;
		return false;
	}
	diagnostic.referencesProcessed = initialWork - remainingWork;
	diagnostic.sourceIndex		   = -1;
	receivers.Swap( result );
	return true;
}
}
