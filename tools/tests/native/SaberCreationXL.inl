// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/hud/MenuFocus.h"

static_assert( jkx::SaberFocusJK3( 124, 456, 0, 0, true ) == 7 );
static_assert( jkx::SaberFocusJK3( 59, 456, 0, 0, true ) == -1 );
static_assert( jkx::SaberFocusJK3( 124, 456, 0, 0 ) == -1 );
static_assert( jkx::SaberFocusJK3( 124, 456, 2, 1 ) == -1 );

static constexpr bool SaberCreationOrderJK3SP( ) {
	int row = 3;
	// Last color, Back, Continue, then wrap to the hilt (single is fixed).
	return jkx::SaberTabJK3( row, 4, 0, 0, false, true ) == 0 && row == 7 &&
		   jkx::SaberTabJK3( row, 0, 0, 0, false, true ) == 0 && row == 6 &&
		   jkx::SaberTabJK3( row, 0, 0, 0, false, true ) == 0 && row == 1 &&
		   jkx::SaberTabJK3( row, 0, 0, 0, true, true ) == 0 && row == 6 &&
		   jkx::SaberTabJK3( row, 0, 0, 0, true, true ) == 0 && row == 7 &&
		   jkx::SaberTabJK3( row, 0, 0, 0, true, true ) == 4 && row == 3;
}

static_assert( SaberCreationOrderJK3SP( ) );
