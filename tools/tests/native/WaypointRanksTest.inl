// Copyright (C) 2026 JKX
#include "src/game/jkx/ai/WaypointRanks.h"

constexpr bool CheckOutcastRanks( ) {
	struct node_t {
		int first;
		int count;
	};

	// Going via 1 would cost only 2, but Raven already marked 2
	// at cost 9 so the cost-4 branch stays ahead.
	const node_t nodes[]	= { { 0, 3 }, { 3, 2 }, { 5, 2 }, { 7, 1 }, { 8, 0 } };
	const int	 targets[]	= { 1, 2, 3, 0, 2, 0, 1, 0 };
	const int	 costs[]	= { 1, 9, 4, 1, 1, 9, 1, 4 };
	int			 ranks[ 5 ] = { };
	jkx::CalculatePathRanks( 0, 5, nodes, targets, costs, ranks );
	return ranks[ 0 ] == 0 && ranks[ 1 ] == 1 && ranks[ 2 ] == 3 && ranks[ 3 ] == 2 && ranks[ 4 ] == -1;
}

static_assert( CheckOutcastRanks( ) );

static_assert( !jkx::ArenaPathsDue( true, 250, 650 ) );
static_assert( jkx::ArenaPathsDue( true, 250, 651 ) );
static_assert( !jkx::ArenaPathsDue( false, 250, 651 ) );
