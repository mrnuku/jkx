// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr int MAX_STORED_WAYPOINTS = 512;

// G_InitGame allows four retail frames for map objects to link.
// NAV_CheckCalcPaths tests a strict deadline even on a faster server.
constexpr bool ArenaPathsDue( bool pending, int startTime, int now ) {
	return pending && now - startTime > 400;
}

struct rankEdge_t {
	int node;
	int cost;
};

// CNavigator::CalculatePath marks a waypoint on insertion, not removal.
// A later, cheaper route therefore cannot reorder an already queued node.
template<class Node>
constexpr void CalculatePathRanks( int root, int size, const Node *nodes, const int *edges, const int *costs, int *row,
								   rankEdge_t *scratch = nullptr ) {
	for ( int i = 0; i < size; ++i ) {
		row[ i ] = -1;
	}
	rankEdge_t	local[ MAX_STORED_WAYPOINTS ] = { };
	rankEdge_t *queue						  = scratch ? scratch : local;
	int		   count						 = 0;
	int		   rank							 = 0;
	rankEdge_t current						 = { root, 0 };
	for ( ;; ) {
		row[ current.node ] = rank++;
		const Node &node	= nodes[ current.node ];
		for ( int i = node.first; i < node.first + node.count; ++i ) {
			const int target = edges[ i ];
			// Raven pushes every initial edge, even a link to the root.
			if ( rank != 1 && row[ target ] != -1 ) {
				continue;
			}
			row[ target ]		  = -2;
			// Imported graphs can temporarily carry the failed-edge cost.
			const int		 cost = costs[ i ] > 0x7fffffff - current.cost ? 0x7fffffff : current.cost + costs[ i ];
			const rankEdge_t next = { target, cost };
			int				 slot = count++;
			while ( slot > 0 && queue[ ( slot - 1 ) / 2 ].cost > next.cost ) {
				queue[ slot ] = queue[ ( slot - 1 ) / 2 ];
				slot		  = ( slot - 1 ) / 2;
			}
			queue[ slot ] = next;
		}
		if ( count == 0 ) {
			return;
		}
		current				  = queue[ 0 ];
		const rankEdge_t last = queue[ --count ];
		// Pop the lowest cost first, choosing the right child on ties.
		int slot = 0;
		while ( 2 * slot + 1 < count ) {
			int child = 2 * slot + 1;
			if ( child + 1 < count && queue[ child + 1 ].cost <= queue[ child ].cost ) {
				++child;
			}
			if ( last.cost < queue[ child ].cost ) {
				break;
			}
			queue[ slot ] = queue[ child ];
			slot		  = child;
		}
		queue[ slot ] = last;
	}
}
} // namespace jkx
