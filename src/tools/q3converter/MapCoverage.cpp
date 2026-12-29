// Copyright (C) 2026 JKX
#include "MapCoverage.h"
#include <float.h>
#include <math.h>

namespace q3converter {
namespace {

// PROC coordinates can move slightly during dmap's grid snap. Only allow
// that error perpendicular to the surface. Inflating every triangle in
// its own plane would silently bridge actual gaps between adjacent faces.
constexpr double PLANE_TOLERANCE = 0.1;
constexpr int	 MAX_TRIANGLES	 = 1000000;
constexpr int	 LEAF_SIZE		 = 8;

bool Charge( const bspSettings_t &limits, uint64_t &work, uint64_t n = 1 ) {
	if ( work < n || ( limits.cancelled && limits.cancelled( limits.context ) ) ) {
		return false;
	}
	work -= n;
	return true;
}

bool Valid( const coverageTriangle_t &tri ) {
	for ( const float ( &p )[ 3 ] : tri.points ) {
		for ( float x : p ) {
			if ( !( x >= -FLT_MAX && x <= FLT_MAX ) ) {
				return false;
			}
		}
	}
	return true;
}

struct point_t {
	double x;
	double y;
};

struct triangle_t {
	point_t p[ 3 ];
};

double Side( point_t a, point_t b, point_t p ) {
	return ( b.x - a.x ) * ( p.y - a.y ) - ( b.y - a.y ) * ( p.x - a.x );
}

double Length( point_t p, point_t q ) {
	const double x = p.x - q.x;
	const double y = p.y - q.y;
	return sqrt( x * x + y * y );
}

double Dot( const double *a, const double *b ) {
	return a[ 0 ] * b[ 0 ] + a[ 1 ] * b[ 1 ] + a[ 2 ] * b[ 2 ];
}

void Cross( const double *a, const double *b, double *out ) {
	for ( int i = 0; i < 3; ++i ) {
		const int j = ( i + 1 ) % 3;
		const int k = ( i + 2 ) % 3;
		out[ i ]	= a[ j ] * b[ k ] - a[ k ] * b[ j ];
	}
}

struct frame_t {
	double origin[ 3 ];
	double u[ 3 ];
	double v[ 3 ];
	double normal[ 3 ];
	double minimum[ 3 ];
	double maximum[ 3 ];

	double Init( const coverageTriangle_t &source, triangle_t &local ) {
		double edge[ 3 ];
		for ( int axis = 0; axis < 3; ++axis ) {
			const double a	= source.points[ 0 ][ axis ];
			const double b	= source.points[ 1 ][ axis ];
			const double c	= source.points[ 2 ][ axis ];
			origin[ axis ]	= a;
			u[ axis ]		= b - a;
			edge[ axis ]	= c - a;
			minimum[ axis ] = fmin( a, fmin( b, c ) ) - PLANE_TOLERANCE;
			maximum[ axis ] = fmax( a, fmax( b, c ) ) + PLANE_TOLERANCE;
		}
		Cross( u, edge, normal );
		const double twiceArea = sqrt( Dot( normal, normal ) );
		const double length	   = sqrt( Dot( u, u ) );
		if ( twiceArea <= 1e-12 ) {
			return 0;
		}
		for ( int axis = 0; axis < 3; ++axis ) {
			u[ axis ] /= length;
			normal[ axis ] /= twiceArea;
		}
		Cross( normal, u, v );
		local.p[ 0 ] = { 0, 0 };
		local.p[ 1 ] = { length, 0 };
		local.p[ 2 ] = { Dot( edge, u ), twiceArea / length };
		return twiceArea * 0.5;
	}

	bool Project( const coverageTriangle_t &target, bool twoSided, triangle_t &local ) const {
		double heights[ 3 ];
		for ( int i = 0; i < 3; ++i ) {
			double delta[ 3 ];
			for ( int axis = 0; axis < 3; ++axis ) {
				delta[ axis ] = double( target.points[ i ][ axis ] ) - origin[ axis ];
			}
			heights[ i ] = Dot( delta, normal );
			if ( fabs( heights[ i ] ) > PLANE_TOLERANCE ) {
				return false;
			}
			local.p[ i ] = { Dot( delta, u ), Dot( delta, v ) };
		}
		// Reject steep faces that happen to fit in the slab (thin triangles).
		const point_t a = local.p[ 0 ];
		const point_t b = local.p[ 1 ];
		const point_t c = local.p[ 2 ];
		const double  z = Side( a, b, c );
		const double  x =
			( b.y - a.y ) * ( heights[ 2 ] - heights[ 0 ] ) - ( c.y - a.y ) * ( heights[ 1 ] - heights[ 0 ] );
		const double y =
			( c.x - a.x ) * ( heights[ 1 ] - heights[ 0 ] ) - ( b.x - a.x ) * ( heights[ 2 ] - heights[ 0 ] );
		if ( fabs( z ) <= 1e-12 || ( x * x + y * y ) > 0.01 * z * z ) {
			return false;
		}
		if ( z < 0 ) {
			if ( !twoSided ) {
				return false;
			}
			local.p[ 1 ] = c;
			local.p[ 2 ] = b;
		}
		return true;
	}

	// Raven faces are clockwise. Clip each remaining fragment against the
	// PROC area tree just outside the original surface. Its center alone may
	// be buried even when part of the fragment opens onto a playable area.
	bool Visible( const triangle_t &tri, coverageResult_t &out, const idList<procNode_t> &areas, bool twoSided,
				  const bspSettings_t &limits, uint64_t &work ) const {
		struct task_t {
			triangle_t tri;
			int		   node;
			bool	   back;
		};

		task_t pending[ 512 ];
		int	   count = 1;
		pending[ 0 ] = { tri, 0, false };
		while ( count ) {
			task_t t = pending[ --count ];
			for ( ;; ) {
				if ( !Charge( limits, work ) )
					return false;
				const procNode_t &node			 = areas[ t.node ];
				const double	  originDistance = Dot( node.plane, origin ) + node.plane[ 3 ] +
												   ( t.back ? 0.125 : -0.125 ) * Dot( node.plane, normal );
				const double	  du = Dot( node.plane, u ), dv = Dot( node.plane, v );
				double			  d[ 3 ];
				int				  negative = 0;
				for ( int i = 0; i < 3; ++i ) {
					d[ i ] = originDistance + du * t.tri.p[ i ].x + dv * t.tri.p[ i ].y;
					negative += d[ i ] < 0;
				}
				if ( negative == 0 || negative == 3 ) {
					t.node = node.child[ negative == 3 ];
					if ( t.node > 0 )
						continue;
					if ( t.node < 0 )
						Accumulate( t.tri, out );
					else if ( twoSided && !t.back ) {
						t.back = true;
						t.node = 0;
						continue;
					}
					break;
				}
				point_t poly[ 2 ][ 4 ];
				int		n[ 2 ] = { };
				for ( int i = 0; i < 3; ++i ) {
					int			  j = ( i + 1 ) % 3;
					const point_t a = t.tri.p[ i ], b = t.tri.p[ j ];
					int			  side			= d[ i ] < 0;
					poly[ side ][ n[ side ]++ ] = a;
					if ( side != ( d[ j ] < 0 ) ) {
						double	f = d[ i ] / ( d[ i ] - d[ j ] );
						point_t q = { a.x + ( b.x - a.x ) * f, a.y + ( b.y - a.y ) * f };
						for ( int k = 0; k < 2; k++ )
							poly[ k ][ n[ k ]++ ] = q;
					}
				}
				for ( int k = 0; k < 2; k++ ) {
					for ( int i = 2; i < n[ k ]; i++ ) {
						triangle_t part = { { poly[ k ][ 0 ], poly[ k ][ i - 1 ], poly[ k ][ i ] } };
						if ( fabs( Side( part.p[ 0 ], part.p[ 1 ], part.p[ 2 ] ) ) <= 1e-12 )
							continue;
						int child = node.child[ k ];
						if ( child < 0 )
							Accumulate( part, out );
						else if ( child > 0 || ( twoSided && !t.back ) ) {
							if ( count >= 512 )
								return false;
							pending[ count++ ] = { part, child, t.back || child == 0 };
						}
					}
				}
				break;
			}
		}
		return true;
	}

	void Accumulate( const triangle_t &tri, coverageResult_t &out ) const {
		const point_t a			= tri.p[ 0 ];
		const point_t b			= tri.p[ 1 ];
		const point_t c			= tri.p[ 2 ];
		const double  twiceArea = fabs( Side( a, b, c ) );
		if ( twiceArea <= 1e-12 ) {
			return;
		}
		const double la		   = Length( b, c );
		const double lb		   = Length( c, a );
		const double lc		   = Length( a, b );
		const double perimeter = la + lb + lc;
		const double radius	   = twiceArea / perimeter;
		double		 point[ 3 ];
		const double x = ( la * a.x + lb * b.x + lc * c.x ) / perimeter;
		const double y = ( la * a.y + lb * b.y + lc * c.y ) / perimeter;
		for ( int i = 0; i < 3; ++i ) {
			point[ i ] = origin[ i ] + x * u[ i ] + y * v[ i ];
		}
		out.missingArea += 0.5 * twiceArea;
		if ( radius > out.radius ) {
			out.radius = radius;
			memcpy( out.point, point, sizeof( point ) );
		}
	}
};

// The intersection of two triangles is convex with at most six vertices.
// At each clipping edge, save the outside part and pass only the inside
// to the next edge. This partitions the difference without double-counting
// any overlap, including duplicate PROC surfaces.
struct polygon_t {
	// Roundoff can alternate signs around a shared corner. Even without
	// convexity each discarded vertex adds at most two crossings, and each
	// retained vertex has at most two incident crossings. A half-space clip
	// thus emits at most N + floor(N / 2) points per side (3 -> 4 -> 6 -> 9).
	static constexpr int CAPACITY = 9;
	point_t				 p[ CAPACITY ];
	int					 count;

	bool Append( point_t value ) {
		if ( count > 0 && fabs( p[ count - 1 ].x - value.x ) <= 1e-9 && fabs( p[ count - 1 ].y - value.y ) <= 1e-9 ) {
			return true;
		}
		if ( count == CAPACITY ) {
			return false;
		}
		p[ count++ ] = value;
		return true;
	}

	bool HasArea( ) const {
		for ( int i = 2; i < count; ++i ) {
			if ( Side( p[ 0 ], p[ i - 1 ], p[ i ] ) > 1e-12 ) {
				return true;
			}
		}
		return false;
	}

	bool Split( point_t a, point_t b, polygon_t &inside, polygon_t &outside ) const {
		inside.count = outside.count = 0;
		point_t prev				 = p[ count - 1 ];
		double	d					 = Side( a, b, prev );
		for ( int i = 0; i < count; ++i ) {
			const point_t next = p[ i ];
			const double  e	   = Side( a, b, next );
			if ( ( d < 0 && e > 0 ) || ( d > 0 && e < 0 ) ) {
				const double  t	  = d / ( d - e );
				const point_t hit = { prev.x + t * ( next.x - prev.x ), prev.y + t * ( next.y - prev.y ) };
				if ( !inside.Append( hit ) || !outside.Append( hit ) ) {
					return false;
				}
			}
			if ( ( e >= 0 && !inside.Append( next ) ) || ( e <= 0 && !outside.Append( next ) ) ) {
				return false;
			}
			d	 = e;
			prev = next;
		}
		return true;
	}
};

struct fragments_t {
	idList<triangle_t> pieces;
	uint64_t		   budget;

	bool Add( const triangle_t &tri ) {
		const int n = pieces.Num( );
		if ( n >= MAX_TRIANGLES ) {
			return false;
		}
		if ( n == pieces.NumAllocated( ) ) {
			const int capacity = n > MAX_TRIANGLES / 2 ? MAX_TRIANGLES : ( n ? 2 * n : 4 );
			if ( uint64_t( n + capacity ) * sizeof( triangle_t ) > budget ) {
				return false;
			}
			pieces.Resize( capacity );
		}
		pieces.SetNum( n + 1, false );
		pieces[ n ] = tri;
		return true;
	}

	bool Subtract( const triangle_t &clip, const bspSettings_t &limits, uint64_t &work ) {
		if ( !Charge( limits, work, pieces.Num( ) ) ) {
			return false;
		}
		// Work backwards. The last element swapped into a vacated slot is
		// already outside this target and must not be clipped a second time.
		for ( int i = pieces.Num( ) - 1; i >= 0; --i ) {
			const triangle_t &part	  = pieces[ i ];
			polygon_t		  in[ 2 ] = { };
			polygon_t		  out[ 3 ];
			in[ 0 ]	 = { { part.p[ 0 ], part.p[ 1 ], part.p[ 2 ] }, 3 };
			int edge = 0;
			for ( ; edge < 3; ++edge ) {
				polygon_t &next = in[ ( edge + 1 ) % 2 ];
				if ( !in[ edge % 2 ].Split( clip.p[ edge ], clip.p[ ( edge + 1 ) % 3 ], next, out[ edge ] ) ) {
					return false;
				}
				if ( next.count < 3 ) {
					break;
				}
			}
			// A disjoint triangle must not fragment the remaining geometry.
			if ( edge != 3 || !in[ 1 ].HasArea( ) ) {
				continue;
			}
			pieces[ i ] = pieces[ pieces.Num( ) - 1 ];
			pieces.SetNum( pieces.Num( ) - 1, false );
			for ( const polygon_t &poly : out ) {
				for ( int j = 2; j < poly.count; ++j ) {
					const triangle_t tri = { { poly.p[ 0 ], poly.p[ j - 1 ], poly.p[ j ] } };
					if ( Side( tri.p[ 0 ], tri.p[ 1 ], tri.p[ 2 ] ) > 1e-12 && !Add( tri ) ) {
						return false;
					}
				}
			}
		}
		return true;
	}
};
} // namespace

uint64_t mapCoverage_t::MemoryBytes( ) const {
	return uint64_t( triangles.NumAllocated( ) ) * sizeof( coverageTriangle_t ) +
		   uint64_t( nodes.NumAllocated( ) ) * sizeof( node_t );
}

bool mapCoverage_t::Build( idList<coverageTriangle_t> &targets, const bspSettings_t &limits, uint64_t &remainingWork ) {
	nodes.Clear( );
	triangles.Clear( );
	const int total = targets.Num( );
	if ( total > MAX_TRIANGLES || !Charge( limits, remainingWork, total ) ) {
		return false;
	}
	// Each split leaves at least two triangles per child, so at most N
	// nodes are needed for N targets, including the single-triangle case.
	if ( uint64_t( targets.NumAllocated( ) ) * sizeof( coverageTriangle_t ) + uint64_t( total ) * sizeof( node_t ) >
		 limits.memoryLimit ) {
		return false;
	}
	for ( int i = 0; i < total; ++i ) {
		if ( !Valid( targets[ i ] ) ) {
			return false;
		}
	}
	triangles.Swap( targets );
	if ( total == 0 ) {
		return true;
	}
	nodes.Resize( total );
	if ( BuildNode( 0, total, 1, limits, remainingWork ) ) {
		return true;
	}
	nodes.Clear( );
	triangles.Swap( targets );
	return false;
}

bool mapCoverage_t::BuildNode( int first, int count, int depth, const bspSettings_t &limits, uint64_t &remainingWork ) {
	if ( depth > limits.maximumDepth || !Charge( limits, remainingWork, count ) ) {
		return false;
	}
	node_t node = { };
	node.first	= first;
	for ( int axis = 0; axis < 3; ++axis ) {
		node.minimum[ axis ] = FLT_MAX;
		node.maximum[ axis ] = -FLT_MAX;
	}
	for ( int i = first; i < first + count; ++i ) {
		for ( const float ( &p )[ 3 ] : triangles[ i ].points ) {
			for ( int axis = 0; axis < 3; ++axis ) {
				node.minimum[ axis ] = fminf( node.minimum[ axis ], p[ axis ] );
				node.maximum[ axis ] = fmaxf( node.maximum[ axis ], p[ axis ] );
			}
		}
	}
	const int index = nodes.Num( );
	nodes.SetNum( index + 1, false );
	if ( count <= LEAF_SIZE ) {
		node.count = count;
	} else {
		int axis = 0;
		for ( int i = 1; i < 3; ++i ) {
			if ( double( node.maximum[ i ] ) - node.minimum[ i ] >
				 double( node.maximum[ axis ] ) - node.minimum[ axis ] ) {
				axis = i;
			}
		}
		const double center = ( double( node.minimum[ axis ] ) + node.maximum[ axis ] ) * 0.5;
		int			 middle = first;
		for ( int i = first; i < first + count; ++i ) {
			const coverageTriangle_t &tri = triangles[ i ];
			if ( ( double( tri.points[ 0 ][ axis ] ) + tri.points[ 1 ][ axis ] + tri.points[ 2 ][ axis ] ) <
				 3 * center ) {
				const coverageTriangle_t swap = triangles[ middle ];
				triangles[ middle++ ]		  = tri;
				triangles[ i ]				  = swap;
			}
		}
		if ( middle - first < count / 4 || first + count - middle < count / 4 ) {
			middle = first + count / 2;
		}
		if ( !BuildNode( first, middle - first, depth + 1, limits, remainingWork ) ||
			 !BuildNode( middle, first + count - middle, depth + 1, limits, remainingWork ) ) {
			return false;
		}
	}
	// Preorder layout allows a query to skip whole subtrees without a stack.
	node.escape	   = nodes.Num( );
	nodes[ index ] = node;
	return true;
}

bool mapCoverage_t::Measure( const coverageTriangle_t &source, const bspSettings_t &limits, uint64_t &remainingWork,
							 coverageResult_t &out, bool twoSided, const idList<procNode_t> *areas ) const {
	out = coverageResult_t( );
	if ( !Valid( source ) || MemoryBytes( ) > limits.memoryLimit || !Charge( limits, remainingWork ) ) {
		return false;
	}
	frame_t			 frame;
	triangle_t		 local;
	coverageResult_t result;
	result.sourceArea = frame.Init( source, local );
	if ( !result.sourceArea ) {
		return true;
	}
	fragments_t fragments;
	fragments.budget = limits.memoryLimit - MemoryBytes( );
	if ( !fragments.Add( local ) ) {
		return false;
	}
	for ( int index = 0; index < nodes.Num( ) && fragments.pieces.Num( ); ) {
		const node_t &node = nodes[ index ];
		if ( !Charge( limits, remainingWork ) ) {
			return false;
		}
		bool overlaps = true;
		for ( int axis = 0; axis < 3; ++axis ) {
			if ( node.minimum[ axis ] > frame.maximum[ axis ] || node.maximum[ axis ] < frame.minimum[ axis ] ) {
				overlaps = false;
			}
		}
		if ( !overlaps ) {
			index = node.escape;
			continue;
		}
		++index;
		for ( int i = node.first; i < node.first + node.count && fragments.pieces.Num( ); ++i ) {
			const coverageTriangle_t &target = triangles[ i ];
			triangle_t				  clip;
			if ( target.material == source.material && frame.Project( target, twoSided, clip ) &&
				 !fragments.Subtract( clip, limits, remainingWork ) ) {
				return false;
			}
		}
	}
	for ( int i = 0; i < fragments.pieces.Num( ); ++i ) {
		if ( !areas || !areas->Num( ) )
			frame.Accumulate( fragments.pieces[ i ], result );
		else if ( !frame.Visible( fragments.pieces[ i ], result, *areas, twoSided, limits, remainingWork ) )
			return false;
	}
	out = result;
	return true;
}

} // namespace q3converter
