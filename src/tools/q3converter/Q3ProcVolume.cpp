// Copyright (C) 2026 JKX
#include "Q3Proc.h"
#include <float.h>
#include <math.h>
#include <string.h>

namespace q3converter {

static const int	PROC_SOLID_LEAF				= -procAreaView_t::MAX_AREAS - 1;
static const int	PROC_FRAGMENT_POINTS		= 768;
static const int	PROC_FRAGMENT_FACES			= 128;
static const double PROC_NORMAL_EPSILON_SQUARED = 1e-12;

struct procPoint_t {
	double xyz[ 3 ];
};

static bool ProcPointIsValid( const double point[ 3 ] ) {
	if ( point == NULL ) {
		return false;
	}
	for ( int axis = 0; axis < 3; ++axis ) {
		if ( !( point[ axis ] >= -FLT_MAX / 8 && point[ axis ] <= FLT_MAX / 8 ) ) {
			return false;
		}
	}
	return true;
}

static double ProcDistance( const procAreaNode_t &node, const double point[ 3 ] ) {
	return node.plane[ 0 ] * point[ 0 ] + node.plane[ 1 ] * point[ 1 ] + node.plane[ 2 ] * point[ 2 ] + node.plane[ 3 ];
}

static int ProcChild( const procAreaNode_t &node, int side ) {
	return node.children[ side ] == 0 ? PROC_SOLID_LEAF : node.children[ side ];
}

static int ProcLeafArea( int leaf ) {
	return leaf == PROC_SOLID_LEAF ? procAreaView_t::SOLID : -1 - leaf;
}

class procQueryBudget_t {
public:
	procQueryBudget_t( const bspSettings_t &limits, uint64_t &remainingWork, procAreaDiagnostic_t &diagnostic )
		: limits( limits ), remainingWork( remainingWork ), diagnostic( diagnostic ) {
		diagnostic = procAreaDiagnostic_t( );
	}

	bool Fail( procAreaError_t error ) {
		diagnostic.error = error;
		return false;
	}

	bool Charge( uint64_t count ) {
		if ( count > remainingWork ) {
			return Fail( PROC_AREA_WORK_LIMIT );
		}
		if ( limits.cancelled != NULL && ( work & 255 ) + count >= 256 && limits.cancelled( limits.context ) ) {
			return Fail( PROC_AREA_CANCELLED );
		}
		work += count;
		remainingWork -= count;
		return true;
	}

	bool Begin( int depth, uint64_t memory ) {
		if ( depth > limits.maximumDepth ) {
			return Fail( PROC_AREA_DEPTH_LIMIT );
		}
		if ( memory > limits.memoryLimit ) {
			return Fail( PROC_AREA_MEMORY_LIMIT );
		}
		if ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
			return Fail( PROC_AREA_CANCELLED );
		}
		return true;
	}

private:
	const bspSettings_t	 &limits;
	uint64_t			 &remainingWork;
	procAreaDiagnostic_t &diagnostic;
	uint64_t			  work = 0;
};

struct procSpan_t {
	double start;
	double end;
	double enterNormal[ 3 ];
	int	   node;
};

static void ProcEnterNormal( const procAreaNode_t &node, int side, double normal[ 3 ] ) {
	const double length =
		sqrt( double( node.plane[ 0 ] ) * node.plane[ 0 ] + double( node.plane[ 1 ] ) * node.plane[ 1 ] +
			  double( node.plane[ 2 ] ) * node.plane[ 2 ] );
	const double scale = side == 0 ? 1.0 / length : -1.0 / length;
	for ( int axis = 0; axis < 3; ++axis ) {
		normal[ axis ] = scale * node.plane[ axis ];
	}
}

bool procAreaView_t::FirstExit( const double start[ 3 ], const double end[ 3 ], int owner, const bspSettings_t &limits,
								uint64_t &remainingWork, procAreaExit_t &out, procAreaDiagnostic_t &diagnostic,
								bool stopAtSolid ) const {
	out = procAreaExit_t( );
	procQueryBudget_t budget( limits, remainingWork, diagnostic );
	if ( owner < 0 || owner >= areaCount || !ProcPointIsValid( start ) || !ProcPointIsValid( end ) ||
		 AreaAt( start ) != owner ) {
		return budget.Fail( PROC_AREA_BAD_QUERY );
	}
	if ( !budget.Begin( treeDepth, uint64_t( treeDepth + 1 ) * sizeof( procSpan_t ) +
									   uint64_t( nodes.NumAllocated( ) ) * sizeof( procAreaNode_t ) ) ) {
		return false;
	}
	idList<procSpan_t> stack;
	stack.SetNum( treeDepth + 1 );
	stack[ 0 ]	= { 0, 1, { 0, 0, 0 }, 0 };
	int pending = 1;
	while ( pending != 0 ) {
		if ( !budget.Charge( 1 ) ) {
			return false;
		}
		procSpan_t span = stack[ --pending ];
		if ( span.node < 0 ) {
			const int area = ProcLeafArea( span.node );
			if ( area == SOLID || ( !stopAtSolid && area != owner ) ) {
				if ( span.enterNormal[ 0 ] == 0 && span.enterNormal[ 1 ] == 0 && span.enterNormal[ 2 ] == 0 ) {
					return budget.Fail( PROC_AREA_BAD_QUERY );
				}
				out.hit		 = true;
				out.fraction = span.start;
				out.area	 = area;
				for ( int axis = 0; axis < 3; ++axis ) {
					out.normal[ axis ] = span.enterNormal[ axis ];
					out.point[ axis ]  = start[ axis ] + ( end[ axis ] - start[ axis ] ) * span.start;
				}
				return true;
			}
			continue;
		}
		diagnostic.sourceNode		  = span.node;
		const procAreaNode_t &node	  = nodes[ span.node ];
		const double		  atStart = ProcDistance( node, start );
		const double		  slope	  = ProcDistance( node, end ) - atStart;
		const double		  d0	  = atStart + slope * span.start;
		const double		  d1	  = atStart + slope * span.end;
		if ( ( d0 < 0 && d1 > 0 ) || ( d0 > 0 && d1 < 0 ) ) {
			const int	 first	  = d0 > 0 ? 0 : 1;
			const double fraction = span.start + ( span.end - span.start ) * d0 / ( d0 - d1 );
			if ( fraction <= span.start || fraction >= span.end ) {
				return budget.Fail( PROC_AREA_BAD_QUERY );
			}
			procSpan_t &later = stack[ pending++ ];
			later			  = span;
			later.start		  = fraction;
			later.node		  = ProcChild( node, 1 - first );
			ProcEnterNormal( node, 1 - first, later.enterNormal );
			span.end  = fraction;
			span.node = ProcChild( node, first );
		} else {
			const int side = ( d0 > 0 || d1 > 0 ) ? 0 : 1;
			if ( side == 0 && d0 == 0 && span.start == 0 ) {
				ProcEnterNormal( node, side, span.enterNormal );
			}
			span.node = ProcChild( node, side );
		}
		stack[ pending++ ] = span;
	}
	diagnostic.sourceNode = -1;
	return true;
}

struct procFragment_t {
	procPoint_t points[ PROC_FRAGMENT_POINTS ];
	int			faces[ PROC_FRAGMENT_FACES ];
	int			pointCount;
	int			faceCount;
	int			node;
};

struct procCapPoint_t {
	procPoint_t point;
	double		angle;
};

static void ProcCopyFragment( const procFragment_t &source, procFragment_t &out ) {
	out.pointCount = source.pointCount;
	out.faceCount  = source.faceCount;
	out.node	   = source.node;
	memcpy( out.points, source.points, size_t( source.pointCount ) * sizeof( out.points[ 0 ] ) );
	memcpy( out.faces, source.faces, size_t( source.faceCount ) * sizeof( out.faces[ 0 ] ) );
}

static bool ProcSamePoint( const procPoint_t &a, const procPoint_t &b ) {
	return a.xyz[ 0 ] == b.xyz[ 0 ] && a.xyz[ 1 ] == b.xyz[ 1 ] && a.xyz[ 2 ] == b.xyz[ 2 ];
}

static bool ProcAppendPoint( procFragment_t &out, int start, const procPoint_t &point, procQueryBudget_t &budget ) {
	if ( out.pointCount != start && ProcSamePoint( out.points[ out.pointCount - 1 ], point ) ) {
		return true;
	}
	if ( out.pointCount == PROC_FRAGMENT_POINTS ) {
		return budget.Fail( PROC_AREA_FRAGMENT_LIMIT );
	}
	out.points[ out.pointCount++ ] = point;
	return true;
}

static bool ProcCloseFace( procFragment_t &out, int start, procQueryBudget_t &budget ) {
	if ( out.pointCount - start > 1 && ProcSamePoint( out.points[ start ], out.points[ out.pointCount - 1 ] ) ) {
		--out.pointCount;
	}
	if ( out.pointCount - start < 3 ) {
		out.pointCount = start;
		return true;
	}
	if ( out.faceCount == PROC_FRAGMENT_FACES ) {
		return budget.Fail( PROC_AREA_FRAGMENT_LIMIT );
	}
	out.faces[ out.faceCount++ ] = out.pointCount - start;
	return true;
}

static bool ProcAppendCap( procCapPoint_t *cap, int &count, const procPoint_t &point, procQueryBudget_t &budget ) {
	if ( !budget.Charge( uint64_t( count ) + 1 ) ) {
		return false;
	}
	for ( int i = 0; i < count; ++i ) {
		if ( ProcSamePoint( cap[ i ].point, point ) ) {
			return true;
		}
	}
	if ( count == PROC_FRAGMENT_POINTS ) {
		return budget.Fail( PROC_AREA_FRAGMENT_LIMIT );
	}
	cap[ count++ ].point = point;
	return true;
}

static bool ProcFinishCap( procCapPoint_t *cap, int count, const double plane[ 4 ], procFragment_t &out,
						   procQueryBudget_t &budget ) {
	if ( count < 3 ) {
		return budget.Fail( PROC_AREA_BAD_QUERY );
	}
	procPoint_t center = { };
	for ( int i = 0; i < count; ++i ) {
		for ( int axis = 0; axis < 3; ++axis ) {
			center.xyz[ axis ] += cap[ i ].point.xyz[ axis ] / count;
		}
	}
	int drop = 0;
	for ( int axis = 1; axis < 3; ++axis ) {
		if ( fabs( plane[ axis ] ) > fabs( plane[ drop ] ) ) {
			drop = axis;
		}
	}
	const int u = ( drop + 1 ) % 3;
	const int v = ( drop + 2 ) % 3;
	for ( int i = 0; i < count; ++i ) {
		cap[ i ].angle = atan2( cap[ i ].point.xyz[ v ] - center.xyz[ v ], cap[ i ].point.xyz[ u ] - center.xyz[ u ] );
		const procCapPoint_t value = cap[ i ];
		int					 j	   = i;
		while ( j > 0 && cap[ j - 1 ].angle > value.angle ) {
			if ( !budget.Charge( 1 ) ) {
				return false;
			}
			cap[ j ] = cap[ j - 1 ];
			--j;
		}
		cap[ j ] = value;
	}
	const int start = out.pointCount;
	for ( int i = 0; i < count; ++i ) {
		if ( !ProcAppendPoint( out, start, cap[ i ].point, budget ) ) {
			return false;
		}
	}
	if ( !ProcCloseFace( out, start, budget ) ) {
		return false;
	}
	if ( out.faceCount < 4 ) {
		return budget.Fail( PROC_AREA_BAD_QUERY );
	}
	return true;
}

static bool ProcClipFragment( const procFragment_t &source, const double plane[ 4 ], int side, procFragment_t &out,
							  procQueryBudget_t &budget ) {
	out.pointCount = 0;
	out.faceCount  = 0;
	out.node	   = source.node;
	procCapPoint_t cap[ PROC_FRAGMENT_POINTS ];
	int			   capCount = 0;
	int			   base		= 0;
	const double   sign		= side == 0 ? 1 : -1;
	for ( int face = 0; face < source.faceCount; ++face ) {
		const int start = out.pointCount;
		const int count = source.faces[ face ];
		if ( !budget.Charge( count ) ) {
			return false;
		}
		for ( int i = 0; i < count; ++i ) {
			const procPoint_t &a  = source.points[ base + i ];
			const procPoint_t &b  = source.points[ base + ( i + 1 ) % count ];
			const double	   da =
				sign * ( plane[ 0 ] * a.xyz[ 0 ] + plane[ 1 ] * a.xyz[ 1 ] + plane[ 2 ] * a.xyz[ 2 ] + plane[ 3 ] );
			const double db =
				sign * ( plane[ 0 ] * b.xyz[ 0 ] + plane[ 1 ] * b.xyz[ 1 ] + plane[ 2 ] * b.xyz[ 2 ] + plane[ 3 ] );
			if ( da >= 0 && !ProcAppendPoint( out, start, a, budget ) ) {
				return false;
			}
			if ( da == 0 && !ProcAppendCap( cap, capCount, a, budget ) ) {
				return false;
			}
			if ( ( da > 0 && db < 0 ) || ( da < 0 && db > 0 ) ) {
				procPoint_t hit;
				// Symmetric weights give identical points when a shared edge is
				// traversed in opposite directions by its two incident faces.
				const double weightA = fabs( db );
				const double weightB = fabs( da );
				for ( int axis = 0; axis < 3; ++axis ) {
					hit.xyz[ axis ] = ( a.xyz[ axis ] * weightA + b.xyz[ axis ] * weightB ) / ( weightA + weightB );
				}
				if ( !ProcAppendPoint( out, start, hit, budget ) || !ProcAppendCap( cap, capCount, hit, budget ) ) {
					return false;
				}
			}
		}
		if ( !ProcCloseFace( out, start, budget ) ) {
			return false;
		}
		base += count;
	}
	return ProcFinishCap( cap, capCount, plane, out, budget );
}

static bool ProcClipFragment( const procFragment_t &source, const procAreaNode_t &node, int side, procFragment_t &out,
							  procQueryBudget_t &budget ) {
	const double plane[ 4 ] = { node.plane[ 0 ], node.plane[ 1 ], node.plane[ 2 ], node.plane[ 3 ] };
	if ( !ProcClipFragment( source, plane, side, out, budget ) ) {
		return false;
	}
	out.node = ProcChild( node, side );
	return true;
}

static bool ProcInitialFrustum( const double corners[ 8 ][ 3 ], procFragment_t &out, procQueryBudget_t &budget ) {
	const int faces[ 6 ][ 4 ] = { { 0, 1, 3, 2 }, { 4, 6, 7, 5 }, { 0, 4, 5, 1 },
								  { 2, 3, 7, 6 }, { 0, 2, 6, 4 }, { 1, 5, 7, 3 } };
	for ( int i = 0; i < 8; ++i ) {
		if ( !ProcPointIsValid( corners[ i ] ) ) {
			return budget.Fail( PROC_AREA_BAD_QUERY );
		}
	}
	out.node						= 0;
	out.pointCount					= 0;
	out.faceCount					= 0;
	const procPoint_t first			= { { corners[ 0 ][ 0 ], corners[ 0 ][ 1 ], corners[ 0 ][ 2 ] } };
	bool			  collapsedNear = true;
	for ( int i = 1; i < 4; ++i ) {
		const procPoint_t point = { { corners[ i ][ 0 ], corners[ i ][ 1 ], corners[ i ][ 2 ] } };
		collapsedNear &= ProcSamePoint( first, point );
	}
	for ( int face = 0; face < 6; ++face ) {
		if ( collapsedNear && face == 0 ) {
			continue;
		}
		int faceCorners[ 4 ];
		int count = 0;
		for ( int i = 0; i < 4; ++i ) {
			const int index = faces[ face ][ i ];
			if ( !collapsedNear || index >= 4 || index == faces[ face ][ 0 ] ) {
				faceCorners[ count++ ] = index;
			}
		}
		const double *origin = corners[ faceCorners[ 0 ] ];
		double		  edges[ 2 ][ 3 ];
		for ( int edge = 0; edge < 2; ++edge ) {
			for ( int axis = 0; axis < 3; ++axis ) {
				edges[ edge ][ axis ] = corners[ faceCorners[ edge + 1 ] ][ axis ] - origin[ axis ];
			}
		}
		double normal[ 3 ];
		double lengthSquared = 0;
		for ( int axis = 0; axis < 3; ++axis ) {
			const int u	   = ( axis + 1 ) % 3;
			const int v	   = ( axis + 2 ) % 3;
			normal[ axis ] = edges[ 0 ][ u ] * edges[ 1 ][ v ] - edges[ 0 ][ v ] * edges[ 1 ][ u ];
			lengthSquared += normal[ axis ] * normal[ axis ];
		}
		if ( lengthSquared <= PROC_NORMAL_EPSILON_SQUARED ) {
			return budget.Fail( PROC_AREA_BAD_QUERY );
		}
		const double epsilon	  = sqrt( lengthSquared ) * 1e-5;
		int			 interiorSide = 0;
		for ( int i = 0; i < 8; ++i ) {
			double distance = 0;
			for ( int axis = 0; axis < 3; ++axis ) {
				distance += normal[ axis ] * ( corners[ i ][ axis ] - origin[ axis ] );
			}
			bool onFace = collapsedNear && i < 4 && face != 1;
			for ( int j = 0; j < count; ++j ) {
				onFace |= i == faceCorners[ j ];
			}
			if ( onFace ) {
				if ( fabs( distance ) > epsilon ) {
					return budget.Fail( PROC_AREA_BAD_QUERY );
				}
			} else {
				const int side = distance > epsilon ? 1 : ( distance < -epsilon ? -1 : 0 );
				if ( side == 0 || ( interiorSide != 0 && side != interiorSide ) ) {
					return budget.Fail( PROC_AREA_BAD_QUERY );
				}
				interiorSide = side;
			}
		}
		for ( int i = 0; i < count; ++i ) {
			memcpy( out.points[ out.pointCount++ ].xyz, corners[ faceCorners[ i ] ], sizeof( procPoint_t ) );
		}
		out.faces[ out.faceCount++ ] = count;
	}
	return true;
}

static double FrustumFragmentVolume( const procFragment_t &fragment ) {
	procPoint_t center = { };
	for ( int i = 0; i < fragment.pointCount; ++i ) {
		for ( int axis = 0; axis < 3; ++axis ) {
			center.xyz[ axis ] += fragment.points[ i ].xyz[ axis ] / fragment.pointCount;
		}
	}
	double volume = 0;
	int	   first  = 0;
	for ( int face = 0; face < fragment.faceCount; ++face ) {
		for ( int i = 1; i + 1 < fragment.faces[ face ]; ++i ) {
			double	  delta[ 3 ][ 3 ];
			const int indices[] = { first, first + i, first + i + 1 };
			for ( int vertex = 0; vertex < 3; ++vertex ) {
				for ( int axis = 0; axis < 3; ++axis ) {
					delta[ vertex ][ axis ] = fragment.points[ indices[ vertex ] ].xyz[ axis ] - center.xyz[ axis ];
				}
			}
			double determinant = 0;
			for ( int axis = 0; axis < 3; ++axis ) {
				const int u = ( axis + 1 ) % 3;
				const int v = ( axis + 2 ) % 3;
				determinant +=
					delta[ 0 ][ axis ] * ( delta[ 1 ][ u ] * delta[ 2 ][ v ] - delta[ 1 ][ v ] * delta[ 2 ][ u ] );
			}
			volume += fabs( determinant ) / 6;
		}
		first += fragment.faces[ face ];
	}
	return volume;
}

bool ConvexFrustumVolume( const double corners[ 8 ][ 3 ], const double ( *clip )[ 3 ], const bspSettings_t &limits,
						  uint64_t &work, double &volume ) {
	volume = 0;
	procAreaDiagnostic_t diagnostic;
	procQueryBudget_t	 budget( limits, work, diagnostic );
	const uint64_t		 memory = 3 * sizeof( procFragment_t ) + PROC_FRAGMENT_POINTS * sizeof( procCapPoint_t );
	if ( corners == NULL || !budget.Begin( 0, memory ) || !budget.Charge( 48 ) ) {
		return false;
	}
	procFragment_t fragment;
	if ( !ProcInitialFrustum( corners, fragment, budget ) ) {
		return false;
	}
	if ( clip != NULL ) {
		procFragment_t boundary;
		if ( !budget.Charge( 48 ) || !ProcInitialFrustum( clip, boundary, budget ) ) {
			return false;
		}
		int first = 0;
		for ( int face = 0; face < boundary.faceCount; ++face ) {
			if ( !budget.Charge( fragment.pointCount + 8 ) ) {
				return false;
			}
			const double *a = boundary.points[ first ].xyz;
			const double *b = boundary.points[ first + 1 ].xyz;
			const double *c = boundary.points[ first + 2 ].xyz;
			first += boundary.faces[ face ];
			double plane[ 4 ] = { };
			for ( int axis = 0; axis < 3; ++axis ) {
				const int u	  = ( axis + 1 ) % 3;
				const int v	  = ( axis + 2 ) % 3;
				plane[ axis ] = ( b[ u ] - a[ u ] ) * ( c[ v ] - a[ v ] ) - ( b[ v ] - a[ v ] ) * ( c[ u ] - a[ u ] );
				plane[ 3 ] -= plane[ axis ] * a[ axis ];
			}
			const double length = sqrt( plane[ 0 ] * plane[ 0 ] + plane[ 1 ] * plane[ 1 ] + plane[ 2 ] * plane[ 2 ] );
			for ( int axis = 0; axis < 4; ++axis ) {
				plane[ axis ] /= length;
			}
			double side = 0;
			for ( int i = 0; i < 8; ++i ) {
				for ( int axis = 0; axis < 3; ++axis ) {
					side += plane[ axis ] * ( clip[ i ][ axis ] - a[ axis ] );
				}
			}
			if ( side == 0 ) {
				return false;
			}
			if ( side < 0 ) {
				for ( int axis = 0; axis < 4; ++axis ) {
					plane[ axis ] = -plane[ axis ];
				}
			}
			bool inside	 = false;
			bool outside = false;
			for ( int i = 0; i < fragment.pointCount; ++i ) {
				const double *point = fragment.points[ i ].xyz;
				const double  distance =
					plane[ 0 ] * point[ 0 ] + plane[ 1 ] * point[ 1 ] + plane[ 2 ] * point[ 2 ] + plane[ 3 ];
				inside |= distance > 1e-7;
				outside |= distance < -1e-7;
			}
			if ( !inside ) {
				return true;
			}
			if ( outside ) {
				procFragment_t clipped;
				if ( !ProcClipFragment( fragment, plane, 0, clipped, budget ) ) {
					return false;
				}
				ProcCopyFragment( clipped, fragment );
			}
		}
	}
	if ( !budget.Charge( fragment.pointCount ) ) {
		return false;
	}
	volume = FrustumFragmentVolume( fragment );
	return volume >= 0 && volume <= DBL_MAX;
}

bool procAreaView_t::ContainsFrustum( const double corners[ 8 ][ 3 ], int owner, const bspSettings_t &limits,
									  uint64_t &remainingWork, procAreaContainment_t &out,
									  procAreaDiagnostic_t &diagnostic, bool allowSolid, const bool *allowedAreas,
									  bool *visitedAreas ) const {
	out = procAreaContainment_t( );
	procQueryBudget_t budget( limits, remainingWork, diagnostic );
	if ( owner < 0 || owner >= areaCount || corners == NULL ) {
		return budget.Fail( PROC_AREA_BAD_QUERY );
	}
	const uint64_t memory = uint64_t( treeDepth + 2 ) * sizeof( procFragment_t ) +
							uint64_t( nodes.NumAllocated( ) ) * sizeof( procAreaNode_t ) +
							PROC_FRAGMENT_POINTS * sizeof( procCapPoint_t );
	if ( !budget.Begin( treeDepth, memory ) || !budget.Charge( 48 ) ) {
		return false;
	}
	idList<procFragment_t> stack;
	stack.SetNum( treeDepth + 1 );
	if ( !ProcInitialFrustum( corners, stack[ 0 ], budget ) ) {
		return false;
	}
	int pending = 1;
	while ( pending != 0 ) {
		procFragment_t &fragment = stack[ pending - 1 ];
		if ( !budget.Charge( fragment.pointCount ) ) {
			return false;
		}
		if ( fragment.node < 0 ) {
			const int area = ProcLeafArea( fragment.node );
			const bool accepted =
				area == SOLID ? allowSolid : ( allowedAreas != NULL ? allowedAreas[ area ] : area == owner );
			if ( !accepted ) {
				out.area = area;
				for ( int i = 0; i < fragment.pointCount; ++i ) {
					for ( int axis = 0; axis < 3; ++axis ) {
						out.point[ axis ] += fragment.points[ i ].xyz[ axis ] / fragment.pointCount;
					}
				}
				if ( AreaAt( out.point ) != area ) {
					out = procAreaContainment_t( );
					return budget.Fail( PROC_AREA_BAD_QUERY );
				}
				return true;
			}
			if ( visitedAreas != NULL && area != SOLID ) {
				visitedAreas[ area ] = true;
			}
			--pending;
			continue;
		}
		diagnostic.sourceNode		   = fragment.node;
		const procAreaNode_t &node	   = nodes[ fragment.node ];
		bool				  positive = false;
		bool				  negative = false;
		for ( int i = 0; i < fragment.pointCount; ++i ) {
			const double distance = ProcDistance( node, fragment.points[ i ].xyz );
			positive |= distance > 0;
			negative |= distance < 0;
		}
		if ( positive && negative ) {
			procFragment_t back;
			if ( !ProcClipFragment( fragment, node, 0, stack[ pending ], budget ) ||
				 !ProcClipFragment( fragment, node, 1, back, budget ) ) {
				return false;
			}
			ProcCopyFragment( back, fragment );
			++pending;
		} else {
			fragment.node = ProcChild( node, positive ? 0 : 1 );
		}
	}
	out.contained		  = true;
	diagnostic.sourceNode = -1;
	return true;
}

} // namespace q3converter
