// Copyright (C) 2026 JKX
#include "src/game/jkx/script/Association.h"

constexpr bool TestFreezeTarget( ) {
	jkx::freezeTarget_t match;
	if ( match.Visit( 0, false, false ) || match.slot != -1 ) {
		return false;
	}
	if ( match.Visit( 1, false, true ) || match.Visit( 3, false, true ) || match.slot != 1 ) {
		return false;
	}
	return match.Visit( 4, true, false ) && match.slot == 4;
}

static_assert( TestFreezeTarget( ) );
static_assert( *jkx::ScriptAlias( jkx::GAME_JK3, false, "", "promoted", true ) == 'p' );
static_assert( *jkx::ScriptAlias( jkx::GAME_JK2, false, "direct", "promoted", true ) == 'd' );
