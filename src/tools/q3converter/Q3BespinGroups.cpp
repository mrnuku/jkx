// Copyright (C) 2026 JKX
#include "Q3BespinGroups.h"
#include "Q3TriangleTrace.h"
#include <math.h>

namespace q3converter {
namespace {
const int MAX_LIGHTS = 370;

struct group_t {
	int first;
	int last;
	int count;
};

static bool Step( const bspSettings_t &limits, uint64_t &work, bespinLayoutDiagnostic_t &diagnostic ) {
	if ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
		diagnostic.error = BESPIN_LAYOUT_CANCELLED;
		return false;
	}
	if ( work == 0 ) {
		diagnostic.error = BESPIN_LAYOUT_LIMIT;
		return false;
	}
	--work;
	return true;
}

static bool Eligible( const retainedLight_t &light ) {
	return !light.protectedSource && !light.startOff && !light.zeroContribution && !light.subtractive;
}

static double DistanceSquared( const float a[ 3 ], const float b[ 3 ] ) {
	double squared = 0;
	for ( int axis = 0; axis < 3; ++axis ) {
		const double delta = double( a[ axis ] ) - b[ axis ];
		squared += delta * delta;
	}
	return squared;
}

static bool SimilarColor( const float a[ 3 ], const float b[ 3 ] ) {
	double dot = 0;
	double aa  = 0;
	double bb  = 0;
	for ( int axis = 0; axis < 3; ++axis ) {
		dot += double( a[ axis ] ) * b[ axis ];
		aa += double( a[ axis ] ) * a[ axis ];
		bb += double( b[ axis ] ) * b[ axis ];
	}
	return aa > 0 && bb > 0 && dot >= 0.98 * sqrt( aa * bb );
}

static bool ValidPoint( const retainedLight_t &light ) {
	if ( light.targetEntity >= 0 || !( light.nativeRadius >= 16 && light.nativeRadius <= 8192 ) ) {
		return false;
	}
	for ( int axis = 0; axis < 3; ++axis ) {
		if ( !( light.origin[ axis ] >= -1000000 && light.origin[ axis ] <= 1000000 ) ||
			 !( light.timeZeroColor[ axis ] >= 0 && light.timeZeroColor[ axis ] <= 1000000 ) ) {
			return false;
		}
	}
	return true;
}

static double RadiusVolume( double radius ) {
	return radius * radius * radius;
}

static double EmitterWeight( const retainedLight_t &light ) {
	const double luma =
		0.2126 * light.timeZeroColor[ 0 ] + 0.7152 * light.timeZeroColor[ 1 ] + 0.0722 * light.timeZeroColor[ 2 ];
	return ( luma > 0.00001 ? luma : 0.00001 ) * RadiusVolume( light.nativeRadius );
}

static bool BuildGroupRow( const retainedLightSet_t &retained, const group_t &group, const int *next,
						   bespinLightLayout_t &layout ) {
	bespinLayoutLight_t	   row	 = { };
	const retainedLight_t &first = *retained.Light( group.first );
	row.firstSource				 = layout.sources.Num( );
	row.sourceCount				 = group.count;
	row.shadows					 = true;
	row.direct					 = Eligible( first );
	if ( group.count == 1 ) {
		layout.sources.Append( first.sourceEntity );
		for ( int axis = 0; axis < 3; ++axis ) {
			row.emitter[ axis ] = first.origin[ axis ];
			row.origin[ axis ]	= first.origin[ axis ];
			row.radius[ axis ]	= first.nativeRadius;
			row.color[ axis ]	= first.timeZeroColor[ axis ];
		}
		layout.lights.Append( row );
		return true;
	}

	double emitter[ 3 ]			= { };
	double integratedColor[ 3 ] = { };
	double totalWeight			= 0;
	for ( int index = group.first; index >= 0; index = next[ index ] ) {
		const retainedLight_t &light = *retained.Light( index );
		layout.sources.Append( light.sourceEntity );
		const double weight = EmitterWeight( light );
		const double volume = RadiusVolume( light.nativeRadius );
		totalWeight += weight;
		for ( int axis = 0; axis < 3; ++axis ) {
			emitter[ axis ] += weight * light.origin[ axis ];
			integratedColor[ axis ] += volume * light.timeZeroColor[ axis ];
		}
	}
	for ( int axis = 0; axis < 3; ++axis ) {
		row.emitter[ axis ] = float( emitter[ axis ] / totalWeight );
		row.origin[ axis ]	= row.emitter[ axis ];
	}
	double enclosingRadius = 0;
	for ( int index = group.first; index >= 0; index = next[ index ] ) {
		const retainedLight_t &light  = *retained.Light( index );
		const double		   extent = light.nativeRadius + sqrt( DistanceSquared( row.emitter, light.origin ) );
		if ( extent > enclosingRadius ) {
			enclosingRadius = extent;
		}
	}
	if ( enclosingRadius > 8192 ) {
		return false;
	}
	float radius = float( enclosingRadius );
	if ( radius < enclosingRadius ) {
		radius = nextafterf( radius, 8192.0f );
	}
	if ( !( radius >= 16 && radius <= 8192 ) ) {
		return false;
	}
	const double volume = RadiusVolume( radius );
	for ( int axis = 0; axis < 3; ++axis ) {
		row.radius[ axis ] = radius;
		const double color = integratedColor[ axis ] / volume;
		if ( !( color >= 0 && color <= 1000000 ) ) {
			return false;
		}
		row.color[ axis ] = float( color );
	}
	layout.lights.Append( row );
	return true;
}
} // namespace

bool BuildBespinPairVisibility( const bspView_t &bsp, const retainedLightSet_t &retained, float distance,
								const worldTriangleTrace_t &triangles, const bspSettings_t &limits,
								uint64_t &remainingWork, idList<bool> &visibility ) {
	visibility.Clear( );
	bspModel_t world;
	const int  count = retained.Count( );
	if ( count <= 0 || count > MAX_LIGHTS || ( distance != 64 && distance != 128 ) || !bsp.ReadModel( 0, world ) ||
		 count * count * sizeof( bool ) + 65536 > limits.memoryLimit ) {
		return false;
	}
	idList<bool> result;
	result.SetNum( count * count );
	bespinLayoutDiagnostic_t diagnostic;
	for ( int i = 0; i < count; ++i ) {
		const retainedLight_t &a = *retained.Light( i );
		result[ i * count + i ]	 = true;
		for ( int j = i + 1; j < count; ++j ) {
			if ( !Step( limits, remainingWork, diagnostic ) ) {
				return false;
			}
			const retainedLight_t &b	 = *retained.Light( j );
			bool				   clear = false;
			if ( Eligible( a ) && Eligible( b ) &&
				 DistanceSquared( a.origin, b.origin ) <= double( distance ) * distance &&
				 SimilarColor( a.timeZeroColor, b.timeZeroColor ) ) {
				const double start[ 3 ] = { a.origin[ 0 ], a.origin[ 1 ], a.origin[ 2 ] };
				const double end[ 3 ]	= { b.origin[ 0 ], b.origin[ 1 ], b.origin[ 2 ] };
				worldRay_t	 hit;
				if ( !TraceWorldRay( bsp, world, start, end, limits, remainingWork, hit ) ) {
					return false;
				}
				clear = hit.brush < 0 && !hit.startSolid;
				if ( clear ) {
					if ( !TraceWorldRay( bsp, world, end, start, limits, remainingWork, hit ) ) {
						return false;
					}
					clear = hit.brush < 0 && !hit.startSolid;
				}
				if ( clear ) {
					worldTriangleHit_t triangleHit;
					if ( !triangles.Trace( start, end, -1, limits, remainingWork, triangleHit ) ) {
						return false;
					}
					clear = triangleHit.surface < 0;
				}
			}
			result[ i * count + j ] = clear;
			result[ j * count + i ] = clear;
		}
	}
	visibility.Swap( result );
	return true;
}

bool BuildBespinLightGroups( const retainedLightSet_t &retained, float distance, const bool *pairVisible,
							 int pairVisibleCount, const bspSettings_t &limits, uint64_t &remainingWork,
							 bespinLightLayout_t &layout, bespinLayoutDiagnostic_t &diagnostic ) {
	layout.lights.Clear( );
	layout.sources.Clear( );
	diagnostic		= bespinLayoutDiagnostic_t( );
	const int count = retained.Count( );
	if ( !retained.IsValid( ) || count <= 0 || count > MAX_LIGHTS || !( distance >= 0 && distance <= 512 ) ||
		 pairVisibleCount != ( pairVisible != NULL ? count * count : 0 ) ) {
		diagnostic.error = BESPIN_LAYOUT_SOURCE;
		return false;
	}
	const uint64_t allocation =
		uint64_t( count ) * ( sizeof( group_t ) + sizeof( bespinLayoutLight_t ) + 2 * sizeof( int ) ) + 4096;
	if ( allocation > limits.memoryLimit ) {
		diagnostic.error = BESPIN_LAYOUT_LIMIT;
		return false;
	}
	const double mergeDistance = double( distance ) * distance;
	group_t		 groups[ MAX_LIGHTS ];
	int			 next[ MAX_LIGHTS ];
	int			 groupCount = 0;
	int			 previous	= -1;
	for ( int i = 0; i < count; ++i ) {
		if ( !Step( limits, remainingWork, diagnostic ) ) {
			return false;
		}
		const retainedLight_t &light = *retained.Light( i );
		if ( light.sourceEntity <= previous || !ValidPoint( light ) ) {
			diagnostic.error = BESPIN_LAYOUT_SOURCE;
			return false;
		}
		previous	 = light.sourceEntity;
		next[ i ]	 = -1;
		int selected = groupCount;
		if ( distance > 0 && Eligible( light ) ) {
			for ( int group = 0; group < groupCount; ++group ) {
				bool compatible = true;
				for ( int j = groups[ group ].first; j >= 0; j = next[ j ] ) {
					if ( !Step( limits, remainingWork, diagnostic ) ) {
						return false;
					}
					const retainedLight_t &member = *retained.Light( j );
					if ( !Eligible( member ) || DistanceSquared( light.origin, member.origin ) > mergeDistance ||
						 !SimilarColor( light.timeZeroColor, member.timeZeroColor ) ||
						 ( pairVisible != NULL &&
						   ( !pairVisible[ i * count + j ] || !pairVisible[ j * count + i ] ) ) ) {
						compatible = false;
						break;
					}
				}
				if ( compatible ) {
					selected = group;
					break;
				}
			}
		}
		if ( selected == groupCount ) {
			groups[ groupCount++ ] = { i, i, 1 };
		} else {
			group_t &group	   = groups[ selected ];
			next[ group.last ] = i;
			group.last		   = i;
			++group.count;
		}
	}

	bespinLightLayout_t staged;
	staged.lights.Resize( groupCount );
	staged.sources.Resize( count );
	for ( int group = 0; group < groupCount; ++group ) {
		if ( !Step( limits, remainingWork, diagnostic ) ) {
			return false;
		}
		if ( !BuildGroupRow( retained, groups[ group ], next, staged ) ) {
			diagnostic.error = BESPIN_LAYOUT_LIMIT;
			return false;
		}
	}
	layout.lights.Swap( staged.lights );
	layout.sources.Swap( staged.sources );
	return true;
}
}
