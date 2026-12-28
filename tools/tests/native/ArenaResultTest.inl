// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/ArenaResult.h"

static_assert( jkx::WaitOnTieMP( false, true, false, 2, true ) );
static_assert( jkx::WaitOnTieMP( true, false, false, 2, true ) );
static_assert( !jkx::WaitOnTieMP( true, true, false, 2, true ) );
static_assert( !jkx::WaitOnTieMP( true, false, true, 3, true ) );
static_assert( !jkx::WaitOnTieMP( false, false, false, 1, true ) );
static_assert( !jkx::WaitOnTieMP( true, false, false, 2, false ) );
static_assert( jkx::IntermissionQueuedMP( 3000 ) == 4000 );

constexpr bool CheckArenaReviewMP( ) {
	int first = 0;
	return jkx::IntermissionDeadlineMP( 1000, 1000, 2, 0, true, false, first ) == 5001 &&
		   jkx::IntermissionDeadlineMP( 5999, 1000, 2, 2, false, true, first ) == 0 &&
		   jkx::IntermissionDeadlineMP( 6000, 1000, 2, 1, false, false, first ) == 16000 &&
		   jkx::IntermissionDeadlineMP( 9000, 1000, 2, 1, false, false, first ) == 16000 &&
		   jkx::IntermissionDeadlineMP( 16000, 1000, 1, 0, false, false, first ) == 0 && first == 0 &&
		   jkx::IntermissionDeadlineMP( 17000, 1000, 2, 1, false, false, first ) == 27000 &&
		   jkx::IntermissionDeadlineMP( 18000, 1000, 2, 2, false, false, first ) == 18000 &&
		   jkx::IntermissionDeadlineMP( 19000, 1000, 0, 0, false, false, first ) == 0 &&
		   jkx::IntermissionDeadlineMP( 20000, 1000, 0, 0, false, true, first ) == 20000;
}

static_assert( CheckArenaReviewMP( ) );
