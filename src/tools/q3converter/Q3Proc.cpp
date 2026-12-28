// Copyright (C) 2026 JKX
#include "Q3Proc.h"
#include <float.h>
#include <string.h>

namespace q3converter {

bool procAreaBounds_t::AddVertex( const float point[ 3 ] ) {
	for ( int axis = 0; axis < 3; ++axis ) {
		if ( !bspView_t::FloatIsFinite( point[ axis ] ) ) {
			return false;
		}
	}
	for ( int axis = 0; axis < 3; ++axis ) {
		if ( !hasVertices || point[ axis ] < minimum[ axis ] ) {
			minimum[ axis ] = point[ axis ];
		}
		if ( !hasVertices || point[ axis ] > maximum[ axis ] ) {
			maximum[ axis ] = point[ axis ];
		}
	}
	hasVertices = true;
	return true;
}


bool procAreaView_t::Adopt( idList<procAreaNode_t> &source, int count, const bspSettings_t &limits,
							uint64_t &remainingWork, procAreaDiagnostic_t &diagnostic ) {
	Clear( );
	diagnostic		= procAreaDiagnostic_t( );
	const int total = source.Num( );
	if ( count < 1 || count > MAX_AREAS || total < 1 || total > MAX_NODES ) {
		diagnostic.error = PROC_AREA_BAD_TREE;
		return false;
	}
	const uint64_t memory =
		uint64_t( source.NumAllocated( ) ) * sizeof( procAreaNode_t ) + uint64_t( total ) * sizeof( int );
	if ( memory > limits.memoryLimit ) {
		diagnostic.error = PROC_AREA_MEMORY_LIMIT;
		return false;
	}
	idList<int> depth;
	depth.SetNum( total );
	memset( depth.Ptr( ), 0, size_t( total ) * sizeof( int ) );
	depth[ 0 ] = 1;
	for ( int i = 0; i < total; ++i ) {
		diagnostic.sourceNode = i;
		if ( remainingWork == 0 ) {
			diagnostic.error = PROC_AREA_WORK_LIMIT;
			return false;
		}
		if ( ( i & 255 ) == 0 && limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
			diagnostic.error = PROC_AREA_CANCELLED;
			return false;
		}
		--remainingWork;
		if ( depth[ i ] == 0 ) {
			diagnostic.error = PROC_AREA_BAD_TREE;
			return false;
		}
		if ( depth[ i ] > limits.maximumDepth ) {
			diagnostic.error = PROC_AREA_DEPTH_LIMIT;
			return false;
		}
		if ( diagnostic.depth < depth[ i ] ) {
			diagnostic.depth = depth[ i ];
		}
		const procAreaNode_t &node	 = source[ i ];
		double				  length = 0;
		for ( int axis = 0; axis < 4; ++axis ) {
			if ( !bspView_t::FloatIsFinite( node.plane[ axis ] ) ) {
				diagnostic.error = PROC_AREA_BAD_TREE;
				return false;
			}
			if ( axis < 3 ) {
				length += double( node.plane[ axis ] ) * node.plane[ axis ];
			}
		}
		// dmap writes an all-zero plane for a single-leaf world.
		const bool singleLeaf = count == 1 && total == 1 && length == 0 && node.plane[ 3 ] == 0 &&
								node.children[ 0 ] == -1 && node.children[ 1 ] == -1;
		if ( !singleLeaf && ( length < 0.98 || length > 1.02 ) ) {
			diagnostic.error = PROC_AREA_BAD_TREE;
			return false;
		}
		for ( int side = 0; side < 2; ++side ) {
			const int child = node.children[ side ];
			if ( child < -count || child >= total || ( child > 0 && ( child <= i || depth[ child ] != 0 ) ) ) {
				diagnostic.error = PROC_AREA_BAD_TREE;
				return false;
			}
			if ( child > 0 ) {
				depth[ child ] = depth[ i ] + 1;
			}
		}
	}
	nodes.Swap( source );
	areaCount			  = count;
	treeDepth			  = diagnostic.depth;
	diagnostic.sourceNode = -1;
	return true;
}

void procAreaView_t::Clear( ) {
	nodes.Clear( );
	areaCount = 0;
	treeDepth = 0;
}

int procAreaView_t::AreaAt( const double point[ 3 ] ) const {
	if ( areaCount == 0 || point == NULL ) {
		return INVALID;
	}
	float nativePoint[ 3 ];
	for ( int axis = 0; axis < 3; ++axis ) {
		if ( !( point[ axis ] >= -FLT_MAX && point[ axis ] <= FLT_MAX ) ) {
			return INVALID;
		}
		nativePoint[ axis ] = float( point[ axis ] );
	}
	int index = 0;
	do {
		const procAreaNode_t &node	   = nodes[ index ];
		const float			  distance = node.plane[ 0 ] * nativePoint[ 0 ] + node.plane[ 1 ] * nativePoint[ 1 ] +
										 node.plane[ 2 ] * nativePoint[ 2 ] + node.plane[ 3 ];
		// Match the renderer: points exactly on a split take the negative child.
		index = node.children[ distance > 0 ? 0 : 1 ];
	} while ( index > 0 );
	return index == 0 ? SOLID : -1 - index;
}

} // namespace q3converter
