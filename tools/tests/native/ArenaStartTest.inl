// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/ArenaStart.h"

static_assert( jkx::InitialStartMP( true, false, false, false, false ) );
static_assert( !jkx::InitialStartMP( false, false, false, false, false ) );
static_assert( !jkx::InitialStartMP( true, true, false, false, false ) );
static_assert( !jkx::InitialStartMP( true, false, true, false, false ) );
static_assert( !jkx::InitialStartMP( true, false, false, true, false ) );
static_assert( !jkx::InitialStartMP( true, false, false, false, true ) );
static_assert( jkx::SiegeStartCount( 6, 2 ) == 2 );
static_assert( jkx::SiegeStartCount( 6, 0 ) == 6 );
static_assert( jkx::SiegeStartCount( 0, 0 ) == 0 );
static_assert( jkx::ArenaRetryCount( 2, 5 ) == 2 );
static_assert( jkx::ArenaRetryCount( 0, 3 ) == 3 );
static_assert( jkx::ArenaRetryCount( 0, 0 ) == 0 );

static constexpr bool CheckArenaStartOrder( ) {
	jkx::spectatorStarts_t starts = { };
	for ( int i = 0; i < 65; ++i ) {
		starts.Add( i, 30.0f );
	}
	starts.Add( 65, 50.0f );
	return starts.count == 64 && starts.Choices( ) == 32 && starts.indices[ 0 ] == 65 && starts.indices[ 1 ] == 0 &&
		   starts.indices[ 31 ] == 30 && starts.indices[ 63 ] == 62;
}

static_assert( CheckArenaStartOrder( ) );
